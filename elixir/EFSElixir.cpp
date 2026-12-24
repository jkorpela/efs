/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSElixir.cpp
* Date    : 12/18/2026
* Author  : Juha Korpela
*
* SPDX-License-Identifier: MIT
*
*******************************************************************************
*
* This software is licensed under the MIT License. Permission is granted to
* use, copy, modify, merge, publish, distribute, sublicense, and sell copies
* of this software, subject to the terms and conditions of the MIT License.
* All copies or substantial portions of this software must retain the
* copyright and permission notices. For the full license text, see the
* accompanying LICENSE file or visit https://opensource.org/license/mit.
*
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
* AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
* OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
* THE SOFTWARE.
*
******************************************************************************/

#include <EFSOperations.hpp>
#include <EFSTimeScaleOperations.hpp>
#include <cmath>
#include <cstring>
#include <erl_nif.h>
#include <memory>

namespace EFS::Elixir {
using Value = ERL_NIF_TERM;
using Env = ErlNifEnv;

// Only compile-time names become atoms. User strings are always binaries.
static Value atom(Env *env, const char *name) { return enif_make_atom(env, name); }

struct Reader {
	Env *env;
	const Value *args;
	bool truth(int i) const { return enif_is_identical(args[i], atom(env, "true")); }
	bool boolean(int i) const { return truth(i) || enif_is_identical(args[i], atom(env, "false")); }
	bool string(int i = 0) const { return enif_is_binary(env, args[i]); }
	bool isInteger(int i) const { return enif_is_number(env, args[i]); }

	std::int64_t integerValue(Value v) const {
		ErlNifSInt64 n;
		if (!enif_get_int64(env, v, &n))
			throw Binding::InvalidType("expected a signed integer");
		return n;
	}
	TimeStamp stampValue(Value v) const {
		ErlNifUInt64 n;
		if (!enif_get_uint64(env, v, &n))
			throw Binding::InvalidType("expected an unsigned timestamp");
		return n;
	}
	double realValue(Value v) const {
		double n;
		return enif_get_double(env, v, &n) ? n : static_cast<double>(integerValue(v));
	}
	std::int64_t integer(int i) const { return integerValue(args[i]); }
	TimeStamp stamp(int i = 0) const { return stampValue(args[i]); }
	std::string text(int i = 0) const {
		ErlNifBinary b;
		if (!enif_inspect_binary(env, args[i], &b))
			throw Binding::InvalidType("expected a binary");
		return {reinterpret_cast<const char *>(b.data), b.size};
	}
	Term term(int i) const {
		Value type, period, step;
		if (!enif_get_map_value(env, args[i], atom(env, "__struct__"), &type) ||
		    !enif_is_identical(type, atom(env, "Elixir.EFS.Term")) ||
		    !enif_get_map_value(env, args[i], atom(env, "period"), &period) ||
		    !enif_get_map_value(env, args[i], atom(env, "step"), &step))
			throw Binding::InvalidType("expected EFS.Term");
		return Binding::checkedTerm(Binding::narrow(integerValue(period)),
		                            Binding::narrow(integerValue(step)));
	}
	template <class F> auto sequence(int i, F convert) const {
		Value head, tail = args[i];
		std::vector<decltype(convert(head))> out;
		while (enif_get_list_cell(env, tail, &head, &tail))
			out.push_back(convert(head));
		if (!enif_is_empty_list(env, tail))
			throw Binding::InvalidType("expected a proper list");
		return out;
	}
	auto fields(int i) const {
		return sequence(i, [this](Value v) { return Binding::narrow(integerValue(v)); });
	}
};

static Value result(Env *env, bool v) { return atom(env, v ? "true" : "false"); }
static Value result(Env *env, double v) {
	if (!std::isfinite(v))
		return enif_make_badarg(env);
	return enif_make_double(env, v);
}
static Value result(Env *env, const std::string &s) {
	Value binary;
	auto data = enif_make_new_binary(env, s.size(), &binary);
	if (!s.empty()) {
		if (!data)
			return enif_raise_exception(env, atom(env, "system_limit"));
		std::memcpy(data, s.data(), s.size());
	}
	return binary;
}
template <class T>
    requires(std::is_integral_v<T> || std::is_enum_v<T>)
static Value result(Env *env, T n) {
	if constexpr (std::is_unsigned_v<T>)
		return enif_make_uint64(env, n);
	return enif_make_int64(env, n);
}
template <class T>
    requires std::is_integral_v<typename T::value_type>
static Value result(Env *env, const T &values) {
	auto list = enif_make_list(env, 0);
	for (auto it = values.rbegin(); it != values.rend(); ++it)
		list = enif_make_list_cell(env, result(env, *it), list);
	return list;
}
static Value result(Env *env, const Term &t) {
	Value keys[] = {atom(env, "__struct__"), atom(env, "period"), atom(env, "step")};
	Value values[] = {atom(env, "Elixir.EFS.Term"), result(env, t.period()), result(env, t.step())};
	Value map;
	if (!enif_make_map_from_arrays(env, keys, values, 3, &map))
		return enif_make_badarg(env);
	return map;
}
static Value raiseError(Env *env, const Error &error) {
	Value keys[] = {atom(env, "__struct__"), atom(env, "__exception__"), atom(env, "message")};
	Value values[] = {atom(env, "Elixir.EFS.Error"), atom(env, "true"), result(env, error.why())};
	Value map;
	if (!enif_make_map_from_arrays(env, keys, values, 3, &map))
		return enif_make_badarg(env);
	return enif_raise_exception(env, map);
}

static Value result(Env *env, std::pair<TimeStamp, int> shift) {
	return enif_make_list2(env, result(env, shift.first), result(env, shift.second));
}

using API = Binding::Operations<Reader>;
struct TimeHost {
	using Input = Value;
	using Output = Value;
	Env *env;
	const Value *args;
	Value arg(int i) const { return args[i]; }
	Value none() const { return atom(env, "nil"); }
	bool nil(Value v) const { return enif_is_identical(v, none()); }
	bool is_map(Value v) const { return enif_is_map(env, v); }
	bool is_list(Value v) const { return enif_is_list(env, v); }
	Value make(std::string_view s) const {
		Value v;
		auto p = enif_make_new_binary(env, s.size(), &v);
		if (!p && !s.empty())
			throw std::bad_alloc();
		if (!s.empty())
			std::memcpy(p, s.data(), s.size());
		return v;
	}
	template <class T>
	    requires std::is_arithmetic_v<T>
	Value make(T v) const {
		return result(env, v);
	}
	Value get(Value v, const char *key) const {
		if (!is_map(v))
			throw Error("Expected a map with string keys");
		Value x;
		return enif_get_map_value(env, v, make(key), &x) ? x : none();
	}
	std::size_t size(Value v) const {
		unsigned n;
		if (!enif_get_list_length(env, v, &n))
			throw Error("Expected a proper list");
		return n;
	}
	Value item(Value v, std::size_t i) const {
		Value head;
		do {
			if (!enif_get_list_cell(env, v, &head, &v))
				throw Error("Invalid list");
		} while (i--);
		return head;
	}
	void each(Value v, auto f) const {
		Value head;
		while (enif_get_list_cell(env, v, &head, &v))
			f(head);
		if (!enif_is_empty_list(env, v))
			throw Error("Expected a proper list");
	}
	auto integer(Value v) const { return Reader{env, &v}.integer(0); }
	auto stamp(Value v) const { return Reader{env, &v}.stamp(); }
	auto real(Value v) const { return Reader{env, &v}.realValue(v); }
	bool boolean(Value v) const {
		Reader r{env, &v};
		if (!r.boolean(0))
			throw Error("Expected a boolean");
		return r.truth(0);
	}
	std::string text(Value v) const { return Reader{env, &v}.text(); }
	Value list(std::size_t n, auto f) const {
		auto list = enif_make_list(env, 0);
		while (n)
			list = enif_make_list_cell(env, f(--n), list);
		return list;
	}
	Value map(std::initializer_list<std::pair<const char *, Value>> fields) const {
		auto v = enif_make_new_map(env);
		for (auto [key, x] : fields)
			if (!enif_make_map_put(env, v, make(key), x, &v))
				throw std::bad_alloc();
		return v;
	}
};
using TimeAPI = Binding::TimeOperations<TimeHost>;
struct TimeResult {
	Value term;
};
static Value result(Env *, TimeResult v) { return v.term; }
template <auto Fn> static TimeResult time_scale(API::Args a) {
	TimeAPI api{{a.env, a.args}, a.count};
	return {(api.*Fn)()};
}

template <auto Fn, int Min, int Max>
static Value call(Env *env, int argc, const Value argv[]) noexcept {
	try {
		const Value *items;
		int n;
		if (argc != 1 || !enif_get_tuple(env, argv[0], &n, &items))
			return enif_make_badarg(env);
		Binding::arity(n, Min, Max);
		API::Args input{{env, items}, n};
		if constexpr (std::is_void_v<decltype(Fn(input))>) {
			Fn(input);
			return atom(env, "nil");
		} else
			return result(env, Fn(input));
	} catch (const Error &error) {
		return raiseError(env, error);
	} catch (const std::logic_error &) {
		return enif_make_badarg(env);
	} catch (const std::bad_alloc &) {
		return enif_raise_exception(env, atom(env, "system_limit"));
	} catch (...) {
		return enif_raise_exception(env, atom(env, "efs_native_error"));
	}
}

// Read the C++ constants when compiling the public modules.
static Value constants(Env *env, int, const Value[]) {
	auto map = enif_make_new_map(env);
#define EFS_CONSTANT(group, name, expr)                                                            \
	if (!enif_make_map_put(env, map, atom(env, #group "_" #name), result(env, expr), &map))        \
		return enif_make_badarg(env);
#include <EFSConstants.inc>
#undef EFS_CONSTANT
	return map;
}

static ErlNifFunc table[] = {
    {"constants", 0, constants, 0},
#define EFS_METHOD(group, name, min, max)                                                          \
	{#group "_" #name, 1, call<API::group##_##name, min, max>, 0},
#include <EFSMethods.inc>
#undef EFS_METHOD
#define EFS_TIME(group, name, min, max)                                                            \
	{#group "_" #name, 1, call<time_scale<&TimeAPI::group##_##name>, min, max>, 0},
#include <EFSTimeScaleMethods.inc>
#undef EFS_TIME
};
} // namespace EFS::Elixir

using EFS::Elixir::table;
ERL_NIF_INIT(Elixir.EFS.Native, table, nullptr, nullptr, nullptr, nullptr)
