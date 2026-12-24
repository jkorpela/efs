/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSPython.cpp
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

#define PY_SSIZE_T_CLEAN
// CPython sets feature macros before the standard library headers are read.
// clang-format off
#include <Python.h>
// clang-format on
#include <EFSOperations.hpp>
#include <EFSTimeScaleOperations.hpp>
#include <memory>

namespace EFS::Python {
struct PythonError {};
using Owner = std::unique_ptr<PyObject, decltype(&Py_DecRef)>;

static std::int64_t integerValue(PyObject *value) {
	if (!PyLong_Check(value) || PyBool_Check(value))
		throw Binding::InvalidType("expected an integer");
	auto n = PyLong_AsLongLong(value);
	if (n == -1 && PyErr_Occurred())
		throw PythonError{};
	return n;
}
static TimeStamp stampValue(PyObject *value) {
	if (!PyLong_Check(value) || PyBool_Check(value))
		throw Binding::InvalidType("expected an integer timestamp");
	auto n = PyLong_AsUnsignedLongLong(value);
	if (PyErr_Occurred())
		throw PythonError{};
	return n;
}
static double realValue(PyObject *value) {
	if ((!PyLong_Check(value) && !PyFloat_Check(value)) || PyBool_Check(value))
		throw Binding::InvalidType("expected a real number");
	auto n = PyFloat_AsDouble(value);
	if (PyErr_Occurred())
		throw PythonError{};
	return n;
}

struct Reader {
	PyObject *args;
	PyObject *at(int i) const { return PyTuple_GET_ITEM(args, i); }
	bool boolean(int i) const { return PyBool_Check(at(i)); }
	bool truth(int i) const { return at(i) == Py_True; }
	bool string(int i = 0) const { return PyUnicode_Check(at(i)); }
	bool isInteger(int i) const { return PyLong_Check(at(i)); }
	std::int64_t integer(int i) const { return integerValue(at(i)); }
	TimeStamp stamp(int i = 0) const { return stampValue(at(i)); }

	std::string text(int i = 0) const {
		if (!string(i))
			throw Binding::InvalidType("expected a string");
		Py_ssize_t size;
		auto data = PyUnicode_AsUTF8AndSize(at(i), &size);
		if (!data)
			throw PythonError{};
		return {data, static_cast<std::size_t>(size)};
	}
	Term term(int i) const {
		Owner parts(PyObject_GetAttrString(at(i), "_parts"), Py_DecRef);
		if (!parts) {
			if (!PyErr_ExceptionMatches(PyExc_AttributeError))
				throw PythonError{};
			PyErr_Clear();
			throw Binding::InvalidType("expected an efs.Term");
		}
		if (!PyTuple_Check(parts.get()) || PyTuple_GET_SIZE(parts.get()) != 2)
			throw Binding::InvalidType("invalid term fields");
		return Binding::checkedTerm(
		    Binding::narrow(integerValue(PyTuple_GET_ITEM(parts.get(), 0))),
		    Binding::narrow(integerValue(PyTuple_GET_ITEM(parts.get(), 1))));
	}
	template <class F> auto sequence(int i, F convert) const {
		auto *seq = at(i);
		if (!PyList_Check(seq) && !PyTuple_Check(seq))
			throw Binding::InvalidType("expected a list or tuple");
		std::vector<decltype(convert(seq))> out;
		const auto size = PySequence_Fast_GET_SIZE(seq);
		out.reserve(size);
		for (Py_ssize_t j = 0; j < size; ++j)
			out.push_back(convert(PySequence_Fast_GET_ITEM(seq, j)));
		return out;
	}
	auto fields(int i) const {
		return sequence(i, [](PyObject *v) { return Binding::narrow(integerValue(v)); });
	}
};

static PyObject *result(bool v) { return PyBool_FromLong(v); }
static PyObject *result(double v) { return PyFloat_FromDouble(v); }
static PyObject *result(const std::string &v) {
	return PyUnicode_FromStringAndSize(v.data(), v.size());
}
static PyObject *result(const Term &t) {
	return Py_BuildValue("(ii)", static_cast<int>(t.period()), t.step());
}
template <class T>
    requires(std::is_integral_v<T> || std::is_enum_v<T>)
static PyObject *result(T n) {
	if constexpr (std::is_unsigned_v<T>)
		return PyLong_FromUnsignedLongLong(n);
	return PyLong_FromLongLong(n);
}
template <class T>
    requires std::is_integral_v<typename T::value_type>
static PyObject *result(const T &values) {
	Owner list(PyList_New(values.size()), Py_DecRef);
	if (!list)
		return nullptr;
	Py_ssize_t index = 0;
	for (auto n : values) {
		auto item = result(n);
		if (!item)
			return nullptr;
		PyList_SET_ITEM(list.get(), index++, item);
	}
	return list.release();
}

static PyObject *result(std::pair<TimeStamp, int> shift) {
	return Py_BuildValue("[Ki]", shift.first, shift.second);
}

using API = Binding::Operations<Reader>;

struct TimeHost {
	using Input = PyObject *;
	using Output = Owner;
	PyObject *args;
	Input arg(int i) const { return PyTuple_GET_ITEM(args, i); }
	bool nil(Input v) const { return v == Py_None; }
	bool is_map(Input v) const { return PyDict_Check(v); }
	bool is_list(Input v) const { return PyList_Check(v) || PyTuple_Check(v); }
	Input get(Input v, const char *key) const {
		if (!is_map(v))
			throw Error("Expected a dictionary with string keys");
		auto *x = PyDict_GetItemString(v, key);
		return x ? x : Py_None;
	}
	std::size_t size(Input v) const {
		if (!is_list(v))
			throw Error("Expected a list or tuple");
		return PySequence_Fast_GET_SIZE(v);
	}
	Input item(Input v, std::size_t i) const { return PySequence_Fast_GET_ITEM(v, i); }
	void each(Input v, auto f) const {
		const auto n = size(v);
		for (std::size_t i = 0; i < n; ++i)
			f(item(v, i));
	}
	auto integer(Input v) const { return integerValue(v); }
	auto stamp(Input v) const { return stampValue(v); }
	auto real(Input v) const { return realValue(v); }
	bool boolean(Input v) const {
		if (!PyBool_Check(v))
			throw Error("Expected a boolean");
		return v == Py_True;
	}
	std::string text(Input v) const {
		if (!PyUnicode_Check(v))
			throw Error("Expected a string");
		Py_ssize_t n;
		auto s = PyUnicode_AsUTF8AndSize(v, &n);
		if (!s)
			throw PythonError{};
		return {s, static_cast<std::size_t>(n)};
	}
	static Output own(Input v) {
		if (!v)
			throw PythonError{};
		return Owner(v, Py_DecRef);
	}
	Output none() const { return own(Py_NewRef(Py_None)); }
	Output make(std::string_view s) const {
		return own(PyUnicode_FromStringAndSize(s.data(), s.size()));
	}
	Output make(const std::string &s) const { return own(result(s)); }
	template <class T>
	    requires std::is_arithmetic_v<T>
	Output make(T v) const {
		return own(result(v));
	}
	Output list(std::size_t n, auto f) const {
		auto output = own(PyList_New(n));
		for (std::size_t i = 0; i < n; ++i)
			PyList_SET_ITEM(output.get(), i, f(i).release());
		return output;
	}
	Output map(std::initializer_list<std::pair<const char *, Output>> values) const {
		auto output = own(PyDict_New());
		for (const auto &[k, v] : values)
			if (PyDict_SetItemString(output.get(), k, v.get()) < 0)
				throw PythonError{};
		return output;
	}
};
using TimeAPI = Binding::TimeOperations<TimeHost>;
template <auto Fn> static Owner time_scale(API::Args a) {
	TimeAPI api{{a.args}, a.count};
	return (api.*Fn)();
}
static PyObject *result(Owner value) { return value.release(); }

template <auto Fn, int Min, int Max> static PyObject *call(PyObject *module, PyObject *args) {
	try {
		const auto n = PyTuple_GET_SIZE(args);
		if (n < Min || n > Max)
			throw Binding::InvalidType("wrong argument count");
		API::Args input{{args}, static_cast<int>(n)};
		if constexpr (std::is_void_v<decltype(Fn(input))>) {
			Fn(input);
			Py_RETURN_NONE;
		} else
			return result(Fn(input));
	} catch (const PythonError &) {
		// The failed Python conversion has already set the exception.
	} catch (const Error &error) {
		Owner type(PyObject_GetAttrString(module, "Error"), Py_DecRef);
		if (type) {
			Owner message(result(error.why()), Py_DecRef);
			if (message)
				PyErr_SetObject(type.get(), message.get());
		}
	} catch (const Binding::InvalidType &error) {
		PyErr_SetString(PyExc_TypeError, error.what());
	} catch (const std::invalid_argument &error) {
		PyErr_SetString(PyExc_ValueError, error.what());
	} catch (const std::out_of_range &error) {
		PyErr_SetString(PyExc_OverflowError, error.what());
	} catch (const std::bad_alloc &) {
		PyErr_NoMemory();
	} catch (const std::exception &error) {
		PyErr_SetString(PyExc_RuntimeError, error.what());
	} catch (...) {
		PyErr_SetString(PyExc_RuntimeError, "unknown native EFS exception");
	}
	return nullptr;
}

static PyMethodDef methods[] = {
#define EFS_METHOD(group, name, min, max)                                                          \
	{#group "_" #name, call<API::group##_##name, min, max>, METH_VARARGS, nullptr},
#include <EFSMethods.inc>
#undef EFS_METHOD
#define EFS_TIME(group, name, min, max)                                                            \
	{#group "_" #name, call<time_scale<&TimeAPI::group##_##name>, min, max>, METH_VARARGS, nullptr},
#include <EFSTimeScaleMethods.inc>
#undef EFS_TIME
    {nullptr, nullptr, 0, nullptr}};

static int initialize(PyObject *module) {
#define EFS_CONSTANT(group, name, expr)                                                            \
	if (const Owner value(result(expr), Py_DecRef);                                                \
	    !value || PyModule_AddObjectRef(module, #group "_" #name, value.get()) < 0)                \
		return -1;
#include <EFSConstants.inc>
#undef EFS_CONSTANT
	return 0;
}

static PyModuleDef_Slot slots[] = {{Py_mod_exec, reinterpret_cast<void *>(initialize)},
                                   {0, nullptr}};
static PyModuleDef definition = {PyModuleDef_HEAD_INIT,
                                 "_efs",
                                 "EFS native operations",
                                 0,
                                 methods,
                                 slots,
                                 nullptr,
                                 nullptr,
                                 nullptr};
} // namespace EFS::Python

PyMODINIT_FUNC PyInit__efs() { return PyModuleDef_Init(&EFS::Python::definition); }
