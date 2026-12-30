/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSRuby.cpp
* Date    : 12/17/2026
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

/// Native Ruby 4 extension for dates, intervals and time scales.
#include <EFSDateTimeCalc.hpp>
#include <EFSTimeScaleOperations.hpp>

#include <array>
#include <memory>
#include <sstream>
#include <string_view>
#include <type_traits>
#include <vector>

#include <ruby.h>

using namespace EFS;
namespace DT = EFS::DateTime;
namespace G = EFS::DateTime::Gregorian;

static VALUE termClass, errorClass;

static_assert(std::is_trivially_destructible_v<Term>);
static const rb_data_type_t termType = {
    "EFS::Term",
    {nullptr, RUBY_TYPED_DEFAULT_FREE, nullptr, nullptr, {nullptr}},
    nullptr,
    nullptr,
    RUBY_TYPED_FREE_IMMEDIATELY};

static VALUE allocateTerm(VALUE klass) {
	Term *ptr;
	VALUE result = TypedData_Make_Struct(klass, Term, &termType, ptr);
	std::construct_at(ptr);
	return result;
}

static Term &term(VALUE obj) {
	Term *ptr;
	TypedData_Get_Struct(obj, Term, &termType, ptr);
	return *ptr;
}

// A Ruby exception normally jumps to the interpreter. Protect conversions that
// can raise while this extension owns C++ strings, streams or array buffers.
struct RubyJump {
	int state;
};

template <class Fn> static VALUE protectedCall(Fn call, int &state) {
	return rb_protect([](VALUE ptr) -> VALUE { return (*reinterpret_cast<Fn *>(ptr))(); },
	                  reinterpret_cast<VALUE>(&call), &state);
}

template <class Fn> static VALUE protectedCall(Fn call) {
	int state = 0;
	VALUE result = protectedCall(call, state);
	if (state)
		throw RubyJump{state};
	return result;
}

static std::string_view view(VALUE v) {
	Check_Type(v, T_STRING);
	return {RSTRING_PTR(v), static_cast<std::size_t>(RSTRING_LEN(v))};
}

static void requireInteger(VALUE v) {
	if (!RB_INTEGER_TYPE_P(v))
		rb_raise(rb_eTypeError, "expected an Integer");
}

static int integer(VALUE v) {
	requireInteger(v);
	return NUM2INT(v);
}

static TimeStamp timestamp(VALUE v) {
	requireInteger(v);
	if (FIXNUM_P(v) ? FIX2LONG(v) < 0 : RBIGNUM_NEGATIVE_P(v))
		rb_raise(rb_eRangeError, "timestamps are unsigned");
	return NUM2ULL(v);
}

static double decimal(VALUE v) {
	if (!RB_INTEGER_TYPE_P(v) && !RB_FLOAT_TYPE_P(v))
		rb_raise(rb_eTypeError, "expected an Integer or Float");
	return NUM2DBL(v);
}

struct Args {
	int count;
	const VALUE *values;
	VALUE self;

	int number(int i, int fallback = 0) const { return i < count ? integer(values[i]) : fallback; }
	TimeStamp stamp(int i = 0) const { return timestamp(values[i]); }
	std::string text(int i = 0) const { return std::string(view(values[i])); }
	bool string(int i = 0) const { return RB_TYPE_P(values[i], T_STRING); }
	bool boolean(int i) const { return values[i] == Qtrue || values[i] == Qfalse; }

	bool flag(int i, bool fallback = false) const {
		if (i >= count)
			return fallback;
		if (!boolean(i))
			rb_raise(rb_eTypeError, "expected true or false");
		return values[i] == Qtrue;
	}

	int bounded(int i, int low, int high) const {
		const int n = number(i);
		if (n < low || n > high)
			rb_raise(rb_eRangeError, "argument %d must be in %d..%d", i + 1, low, high);
		return n;
	}

	Period period(int i) const { return static_cast<Period>(bounded(i, 0, PERIOD_NIU)); }
	int month(int i = 0) const { return bounded(i, 1, 12); }
	int year(int i = 0) const { return bounded(i, DT::MIN_YEAR, DT::MAX_YEAR); }

	TimeStamp checkedStamp() const {
		const auto value = stamp();
		G::require_valid(value);
		return value;
	}

	Term &receiver() const { return term(self); }
	Term &writable() const {
		rb_check_frozen(self);
		return receiver();
	}
};

// Keep Ruby handles distinct from unsigned numeric C++ results.
struct Handle {
	VALUE value;
};
static VALUE result(Handle h) { return h.value; }
static VALUE result(bool value) { return value ? Qtrue : Qfalse; }
static VALUE result(double value) { return DBL2NUM(value); }
static VALUE result(const Term &value) {
	VALUE obj = allocateTerm(termClass);
	term(obj) = value;
	return obj;
}

static VALUE result(const std::string &text) {
	return protectedCall(
	    [&] { return rb_utf8_str_new(text.data(), static_cast<long>(text.size())); });
}

template <class T>
    requires(std::is_integral_v<T> || std::is_enum_v<T>)
static VALUE result(T n) {
	if constexpr (std::is_unsigned_v<T>)
		return ULL2NUM(n);
	return LL2NUM(n);
}

template <class T, std::size_t N> static VALUE result(const std::array<T, N> &items) {
	VALUE array = rb_ary_new_capa(N);
	for (auto item : items)
		rb_ary_push(array, result(item));
	return array;
}

// Ruby calls this boundary with the GVL held. Finish C++ exception handling
// before transferring control to the Ruby exception machinery.
template <int Min, int Max, class Fn> static VALUE invoke(int argc, VALUE *argv, VALUE self) {
	rb_check_arity(argc, Min, Max);
	VALUE exception = Qnil;
	int state = 0;
	try {
		const Args a{argc, argv, self};
		if constexpr (std::is_void_v<decltype(Fn{}(a))>) {
			Fn{}(a);
			return Qnil;
		} else {
			return result(Fn{}(a));
		}
	} catch (const RubyJump &jump) {
		state = jump.state;
	} catch (const Error &error) {
		// Constructing an exception may itself run Ruby code and raise.
		exception = protectedCall(
		    [&] {
			    const auto &message = error.why();
			    return rb_exc_new_str(errorClass, rb_utf8_str_new(message.data(), message.size()));
		    },
		    state);
	} catch (const std::exception &error) {
		exception =
		    protectedCall([&] { return rb_exc_new_cstr(rb_eRuntimeError, error.what()); }, state);
	} catch (...) {
		exception = protectedCall(
		    [] { return rb_exc_new_cstr(rb_eRuntimeError, "Unknown native EFS exception"); },
		    state);
	}
	if (state)
		rb_jump_tag(state);
	rb_exc_raise(exception);
}

template <int Min, int Max = Min, class Fn>
static void function(VALUE scope, const char *name, Fn) {
	rb_define_singleton_method(scope, name, (invoke<Min, Max, Fn>), -1);
}

template <int Min, int Max = Min, class Fn> static void method(VALUE klass, const char *name, Fn) {
	rb_define_method(klass, name, (invoke<Min, Max, Fn>), -1);
}

static void constants(VALUE efs, VALUE dt) {
#define EFS_CONSTANT(name) rb_define_const(efs, #name, INT2NUM(EFS::name))
	EFS_CONSTANT(SUNDAY);
	EFS_CONSTANT(MONDAY);
	EFS_CONSTANT(TUESDAY);
	EFS_CONSTANT(WEDNESDAY);
	EFS_CONSTANT(THURSDAY);
	EFS_CONSTANT(FRIDAY);
	EFS_CONSTANT(SATURDAY);

	EFS_CONSTANT(JANUARY);
	EFS_CONSTANT(FEBRUARY);
	EFS_CONSTANT(MARCH);
	EFS_CONSTANT(APRIL);
	EFS_CONSTANT(MAY);
	EFS_CONSTANT(JUNE);
	EFS_CONSTANT(JULY);
	EFS_CONSTANT(AUGUST);
	EFS_CONSTANT(SEPTEMBER);
	EFS_CONSTANT(OCTOBER);
	EFS_CONSTANT(NOVEMBER);
	EFS_CONSTANT(DECEMBER);

	EFS_CONSTANT(FORMAT_SUMMIT);
	EFS_CONSTANT(FORMAT_MATLAB);
	EFS_CONSTANT(FORMAT_MATLAB_TEFSE);
	EFS_CONSTANT(FORMAT_FULL);
	EFS_CONSTANT(FORMAT_EUROPEAN);
	EFS_CONSTANT(FORMAT_FINNISH);
	EFS_CONSTANT(FORMAT_DATETIME);

	EFS_CONSTANT(PERIOD_NONE);
	EFS_CONSTANT(PERIOD_ZERO);
	EFS_CONSTANT(PERIOD_DAILY);
	EFS_CONSTANT(PERIOD_WEEKLY);
	EFS_CONSTANT(PERIOD_MONTHLY);
	EFS_CONSTANT(PERIOD_YEARLY);
	EFS_CONSTANT(PERIOD_QUARTERLY);
	EFS_CONSTANT(PERIOD_SEMIANNUAL);
	EFS_CONSTANT(PERIOD_NIU);
#undef EFS_CONSTANT

#define DATE_CONSTANT(name) rb_define_const(dt, #name, result(DT::name))
	DATE_CONSTANT(Format_Summit);
	DATE_CONSTANT(Format_Matlab);
	DATE_CONSTANT(Format_Matlab_Terse);
	DATE_CONSTANT(Format_Full);
	DATE_CONSTANT(Format_European);
	DATE_CONSTANT(Format_Finnish);
	DATE_CONSTANT(DATE_PART);
	DATE_CONSTANT(MIN_MILLISECOND);
	DATE_CONSTANT(MAX_MILLISECOND);
	DATE_CONSTANT(NS_PER_MS);
	DATE_CONSTANT(MAX_NANOSECOND);
	DATE_CONSTANT(MIN_YEAR);
	DATE_CONSTANT(MAX_YEAR);
	DATE_CONSTANT(MIN_DATE);
	DATE_CONSTANT(MAX_DATE);
	DATE_CONSTANT(MIN_DATETIME);
	DATE_CONSTANT(MAX_DATETIME);
	DATE_CONSTANT(INVALID_DATETIME);
#undef DATE_CONSTANT
}

// When two native spellings share one Ruby name, the C++ forwarding function
// calls the canonical implementation. Register the Ruby method only once.
static void dates(VALUE dt) {
	function<7>(dt, "make_ns", [](Args a) {
		return DT::make_ns(a.number(0), a.number(1), a.number(2), a.number(3), a.number(4),
		                   a.number(5), a.number(6));
	});
	function<1, 8>(dt, "make", [](Args a) {
		if (a.count == 1)
			return DT::make(a.text());
		rb_check_arity(a.count, 3, 8);
		return DT::make(a.number(0), a.number(1), a.number(2), a.number(3), a.number(4),
		                a.number(5), a.number(6), a.flag(7, true));
	});
	// Eight-digit inputs and valid packed timestamps occupy disjoint ranges.
	function<1, 4>(dt, "date", [](Args a) -> TimeStamp {
		if (a.count == 1 && a.string())
			return DT::date(a.text());
		if (a.count == 1 && a.stamp() >= DT::MIN_DATETIME)
			return DT::date(a.stamp());
		if (a.count <= 2)
			return DT::date(a.number(0), a.flag(1, true));
		return DT::date(a.number(0), a.number(1), a.number(2), a.flag(3, true));
	});
	function<1>(dt, "day_number", [](Args a) { return DT::date(a.stamp()); });
	function<3, 4>(dt, "set_ymd", [](Args a) {
		return DT::set_ymd(a.number(0), a.number(1), a.number(2), a.flag(3, true));
	});
	function<1>(dt, "get_ymd", [](Args a) {
		std::array<int, 3> fields;
		DT::get_ymd(a.stamp(), fields[0], fields[1], fields[2]);
		return fields;
	});
	function<1>(dt, "get_ns", [](Args a) {
		int y, m, d, h, minute, s, ns;
		DT::get_ns(a.stamp(), y, m, d, h, minute, s, ns);
		return std::array{y, m, d, h, minute, s, ns};
	});
	function<1, 2>(dt, "get", [](Args a) {
		int y, m, d, h, min, s, ms;
		switch (a.number(1, 7)) {
		case 3:
			DT::get(a.stamp(), y, m, d);
			return Handle{result(std::array{y, m, d})};
		case 7:
			DT::get(a.stamp(), y, m, d, h, min, s, ms);
			return Handle{result(std::array{y, m, d, h, min, s, ms})};
		default:
			rb_raise(rb_eArgError, "get expects 3 or 7 fields");
		}
	});
	function<1, 2>(dt, "from_yyyymmdd",
	               [](Args a) { return DT::from_YYYYMMDD(a.number(0), a.flag(1, true)); });
	function<1>(dt, "parse", [](Args a) { return DT::parse(a.text()); });
	function<1>(dt, "from_string", [](Args a) { return DT::from_string(a.text()); });
	function<0, 2>(dt, "to_s", [](Args a) {
		if (a.count == 0)
			return Handle{rb_call_super(0, nullptr)};
		const auto stamp = a.stamp();
		if (a.count == 1)
			return Handle{result(DT::to_s(stamp))};
		const auto format = static_cast<Format>(a.bounded(1, FORMAT_SUMMIT, FORMAT_DATETIME));
		return Handle{result(DT::to_s(stamp, format))};
	});
	function<1, 2>(dt, "to_string", [](Args a) {
		if (a.count == 1)
			return DT::to_string(a.stamp());
		return DT::to_string(a.stamp(), static_cast<DT::DateFormat>(
		                                    a.bounded(1, DT::Format_Summit, DT::Format_Finnish)));
	});
	function<0>(dt, "today", [](Args) { return DT::today(); });
	function<0>(dt, "now", [](Args) { return DT::now(); });
	function<2>(dt, "days_between", [](Args a) { return DT::days_between(a.stamp(), a.stamp(1)); });
	function<1, 3>(dt, "day_of_year", [](Args a) {
		if (a.count == 1)
			return DT::day_of_year(a.stamp());
		rb_check_arity(a.count, 3, 3);
		return DT::day_of_year(a.number(0), a.number(1), a.number(2));
	});
	function<1, 3>(dt, "is_valid_date", [](Args a) {
		if (a.count == 1)
			return DT::is_valid_date(a.stamp());
		rb_check_arity(a.count, 3, 3);
		return DT::is_valid_date(a.number(0), a.number(1), a.number(2));
	});
	function<1, 2>(dt, "days_in_month", [](Args a) {
		return a.count == 1 ? DT::days_in_month(a.stamp())
		                    : DT::days_in_month(a.number(0), a.number(1));
	});
	function<2>(dt, "month_length", [](Args a) { return DT::month_length(a.month(), a.flag(1)); });
	function<2>(dt, "month_offset", [](Args a) { return DT::month_offset(a.month(), a.flag(1)); });
	function<1>(dt, "year_offset", [](Args a) { return DT::year_offset(a.year()); });
	function<3>(dt, "is_day_in_month",
	            [](Args a) { return DT::is_day_in_month(a.number(0), a.number(1), a.number(2)); });
	function<3>(dt, "is_end_of_february", [](Args a) {
		return DT::is_end_of_february(a.number(0), a.number(1), a.number(2));
	});
	function<1>(dt, "day_of_week", [](Args a) { return DT::day_of_week(a.text()); });
	function<1>(dt, "start_of_day", [](Args a) { return DT::start_of_day(a.stamp()); });
	function<1>(dt, "time", [](Args a) { return DT::time(a.stamp()); });
	function<1>(dt, "year", [](Args a) { return DT::year(a.stamp()); });
	function<1>(dt, "month", [](Args a) { return DT::month(a.stamp()); });
	function<1>(dt, "day", [](Args a) { return DT::day(a.stamp()); });
	function<1>(dt, "hour", [](Args a) { return DT::hour(a.stamp()); });
	function<1>(dt, "minute", [](Args a) { return DT::minute(a.stamp()); });
	function<1>(dt, "second", [](Args a) { return DT::second(a.stamp()); });
	function<1>(dt, "microsecond", [](Args a) { return DT::microsecond(a.stamp()); });
	function<1>(dt, "nanosecond", [](Args a) { return DT::nanosecond(a.stamp()); });
	function<1>(dt, "millisecond", [](Args a) { return DT::millisecond(a.stamp()); });
	function<1>(dt, "weekday", [](Args a) { return DT::weekday(a.stamp()); });
	function<1>(dt, "day_of_month", [](Args a) { return DT::day_of_month(a.stamp()); });
	function<1>(dt, "last_date_in_month", [](Args a) { return DT::last_date_in_month(a.stamp()); });
	function<1>(dt, "first_date_in_month",
	            [](Args a) { return DT::first_date_in_month(a.stamp()); });
	function<1>(dt, "is_weekend", [](Args a) { return DT::is_weekend(a.stamp()); });
	function<1>(dt, "is_week_day", [](Args a) { return DT::is_week_day(a.stamp()); });
	function<1>(dt, "week_day", [](Args a) { return DT::week_day(a.stamp()); });
	function<1>(dt, "third_wednesday_of_month",
	            [](Args a) { return DT::third_wednesday_of_month(a.stamp()); });
	function<1>(dt, "to_yyyymmdd", [](Args a) { return DT::to_YYYYMMDD(a.stamp()); });
	function<1>(dt, "day_of_week_short_name",
	            [](Args a) { return DT::day_of_week_short_name(a.number(0)); });
	function<1>(dt, "day_of_week_name", [](Args a) { return DT::day_of_week_name(a.number(0)); });
	function<1>(dt, "day_of_week_name_upper",
	            [](Args a) { return DT::day_of_weekName(a.number(0)); });
	function<1>(dt, "easter_monday", [](Args a) { return DT::easter_monday(a.number(0)); });
	function<1>(dt, "is_leap_year", [](Args a) { return DT::is_leap_year(a.number(0)); });
	function<1>(dt, "little_year", [](Args a) { return DT::little_year(a.number(0)); });
	function<1>(dt, "big_year", [](Args a) { return DT::big_year(a.number(0)); });
	function<2>(dt, "add_microseconds", [](Args a) {
		requireInteger(a.values[1]);
		return DT::add_microseconds(a.stamp(), NUM2LL(a.values[1]));
	});
	function<2>(dt, "add_nanoseconds", [](Args a) {
		requireInteger(a.values[1]);
		return DT::add_nanoseconds(a.stamp(), NUM2LL(a.values[1]));
	});
	function<2>(dt, "add_milliseconds",
	            [](Args a) { return DT::add_milliseconds(a.stamp(), a.number(1)); });
	function<2>(dt, "add_seconds", [](Args a) { return DT::add_seconds(a.stamp(), a.number(1)); });
	function<2>(dt, "add_minutes", [](Args a) { return DT::add_minutes(a.stamp(), a.number(1)); });
	function<2>(dt, "add_hours", [](Args a) { return DT::add_hours(a.stamp(), a.number(1)); });
	function<2>(dt, "non_leap_days",
	            [](Args a) { return DT::non_leap_days(a.stamp(), a.stamp(1)); });
}

template <bool ViaTerm> static TimeStamp addTerm(Args a) {
	const TimeStamp start = a.stamp();
	const auto &interval = term(a.values[1]);
	switch (a.count) {
	case 2:
		return ViaTerm ? Term::add_term(start, interval) : DT::add_term(start, interval);
	case 3:
		return ViaTerm ? Term::add_term(start, interval, a.number(2))
		               : DT::add_term(start, interval, a.number(2));
	case 5:
		return ViaTerm ? Term::add_term(start, interval, a.number(2), a.number(3), a.flag(4))
		               : DT::add_term(start, interval, a.number(2), a.number(3), a.flag(4));
	default:
		rb_raise(rb_eArgError, "incomplete term adjustment");
	}
}

static void intervals(VALUE dt) {
	function<3>(dt, "same_period",
	            [](Args a) { return DT::same_period(a.stamp(), a.stamp(1), a.period(2)); });
	function<2>(dt, "add_days", [](Args a) { return DT::add_days(a.stamp(), a.number(1)); });
	function<2>(dt, "sub_days", [](Args a) { return DT::sub_days(a.stamp(), a.number(1)); });
	function<2, 4>(dt, "add_weeks", [](Args a) {
		return DT::add_weeks(a.stamp(), a.number(1), a.number(2), a.flag(3));
	});
	function<2, 4>(dt, "sub_weeks", [](Args a) {
		return DT::sub_weeks(a.stamp(), a.number(1), a.number(2), a.flag(3));
	});
	function<2, 4>(dt, "add_months", [](Args a) {
		return DT::add_months(a.stamp(), a.number(1), a.number(2), a.flag(3));
	});
	function<2, 4>(dt, "sub_months", [](Args a) {
		return DT::sub_months(a.stamp(), a.number(1), a.number(2), a.flag(3));
	});
	function<2, 4>(dt, "add_years", [](Args a) {
		return DT::add_years(a.stamp(), a.number(1), a.number(2), a.flag(3));
	});
	function<2, 4>(dt, "sub_years", [](Args a) {
		return DT::sub_years(a.stamp(), a.number(1), a.number(2), a.flag(3));
	});
	function<2, 5>(dt, "add_term", [](Args a) { return addTerm<false>(a); });
}

static void terms() {
	rb_define_alloc_func(termClass, allocateTerm);
	method<0, 2>(termClass, "initialize", [](Args a) {
		auto &t = a.writable();
		if (a.count == 0)
			t = Term();
		else if (a.count == 1 && a.string())
			t = Term(a.text());
		else if (a.count == 1 && rb_obj_is_kind_of(a.values[0], termClass))
			t = Term(term(a.values[0]));
		else
			t = Term(a.period(0), a.number(1, 1));
		return Handle{a.self};
	});
	method<1>(termClass, "initialize_copy", [](Args a) {
		a.writable() = term(a.values[0]);
		return Handle{a.self};
	});
	method<1>(termClass, "replace", [](Args a) {
		a.writable() = term(a.values[0]);
		return Handle{a.self};
	});
	const auto equal = [](Args a) {
		const VALUE other = a.values[0];
		return RTEST(rb_obj_is_kind_of(other, termClass)) && a.receiver() == term(other);
	};
	method<1>(termClass, "==", equal);
	method<1>(termClass, "eql?", equal);
	method<0>(termClass, "hash", [](Args a) {
		const auto &t = a.receiver();
		auto seed = rb_hash_start(static_cast<st_index_t>(t.period()));
		seed = rb_hash_uint(seed, static_cast<st_index_t>(t.step()));
		return Handle{ST2FIX(rb_hash_end(seed))};
	});
	method<0>(termClass, "to_stream", [](Args a) {
		const auto &t = a.receiver();
		std::ostringstream out;
		out << t;
		return out.str();
	});
	function<1>(termClass, "from_stream", [](Args a) {
		std::istringstream in(a.text());
		Term t;
		if (!(in >> t))
			throw Error("Missing term in stream");
		return t;
	});
	function<1>(termClass, "checked_term_offset", [](Args a) {
		requireInteger(a.values[0]);
		return Term::checked_term_offset(NUM2LL(a.values[0]));
	});
	function<3>(termClass, "same_period",
	            [](Args a) { return Term::same_period(a.stamp(), a.stamp(1), a.period(2)); });
	function<2, 5>(termClass, "add_term", [](Args a) { return addTerm<true>(a); });
	method<0>(termClass, "period", [](Args a) { return a.receiver().period(); });
	method<0>(termClass, "step", [](Args a) { return a.receiver().step(); });
	method<0>(termClass, "frequency", [](Args a) { return a.receiver().frequency(); });
	method<0>(termClass, "years", [](Args a) { return a.receiver().years(); });
	method<0>(termClass, "to_s", [](Args a) { return a.receiver().to_s(); });
	method<0>(termClass, "get_period", [](Args a) { return a.receiver().getPeriod(); });
	method<0>(termClass, "get_step", [](Args a) { return a.receiver().getStep(); });
	method<0>(termClass, "get_frequency", [](Args a) { return a.receiver().getFrequency(); });
	method<0>(termClass, "get_years", [](Args a) { return a.receiver().getYears(); });
	method<0>(termClass, "is_negative", [](Args a) { return a.receiver().isNegative(); });
	method<0>(termClass, "is_daily", [](Args a) { return a.receiver().isDaily(); });
	method<0>(termClass, "is_weekly", [](Args a) { return a.receiver().isWeekly(); });
	method<0>(termClass, "is_monthly", [](Args a) { return a.receiver().isMonthly(); });
	method<0>(termClass, "is_yearly", [](Args a) { return a.receiver().isYearly(); });
	method<0>(termClass, "is_zero", [](Args a) { return a.receiver().isZero(); });
	method<0>(termClass, "is_semi_annual", [](Args a) { return a.receiver().isSemiAnnual(); });
	method<0>(termClass, "is_quarterly", [](Args a) { return a.receiver().isQuarterly(); });
	method<0>(termClass, "to_string", [](Args a) { return a.receiver().toString(); });
	method<1>(termClass, "set_period", [](Args a) { a.writable().setPeriod(a.period(0)); });
	method<1>(termClass, "set_step", [](Args a) { a.writable().setStep(a.number(0)); });
	function<1>(termClass, "from_string", [](Args a) { return Term::fromString(a.text()); });
	function<1>(termClass, "from_string_positive_step",
	            [](Args a) { return Term::fromStringPositiveStep(a.text()); });
	function<1>(termClass, "period_from_string",
	            [](Args a) { return Term::periodFromString(a.text()); });
	function<1>(termClass, "period_to_s", [](Args a) { return Term::period_to_s(a.period(0)); });
	function<1>(termClass, "period_to_string",
	            [](Args a) { return Term::periodToString(a.period(0)); });
	function<2>(termClass, "from_dates",
	            [](Args a) { return Term::from_dates(a.stamp(), a.stamp(1)); });
	function<2>(termClass, "infer_from_dates",
	            [](Args a) { return Term::fromDates(a.stamp(), a.stamp(1)); });
	rb_define_alias(termClass, "period=", "set_period");
	rb_define_alias(termClass, "step=", "set_step");
}

static Error diagnostic(VALUE self) {
	const VALUE message = rb_ivar_get(self, rb_intern("@diagnostic"));
	return NIL_P(message) ? Error() : Error(std::string(view(message)));
}

static void errors() {
	method<0, 1>(errorClass, "initialize", [](Args a) {
		VALUE message = a.count ? result(Error(a.text()).why()) : result(Error().why());
		rb_ivar_set(a.self, rb_intern("@diagnostic"), message);
		return Handle{rb_call_super(1, &message)};
	});
	function<1>(errorClass, "from_stream", [](Args a) {
		VALUE message;
		{
			const auto text = a.text();
			std::ostringstream out;
			out << text;
			message = result(Error(out).why());
		}
		return Handle{rb_class_new_instance(1, &message, errorClass)};
	});
	method<0>(errorClass, "why", [](Args a) { return diagnostic(a.self).why(); });
	method<0>(errorClass, "to_s", [](Args a) { return diagnostic(a.self).to_s(); });
	method<0>(errorClass, "to_char",
	          [](Args a) { return std::string(diagnostic(a.self).toChar()); });
}

static void internals(VALUE dt) {
	VALUE g = rb_define_module_under(dt, "Gregorian");
	rb_define_const(g, "FIRST_CALENDAR_YEAR", INT2NUM(G::firstCalendarYear));
	rb_define_const(g, "LAST_CALENDAR_YEAR", INT2NUM(G::lastCalendarYear));
	function<1>(g, "leap", [](Args a) { return G::leap(a.number(0)); });
	function<1>(g, "valid_timestamp", [](Args a) { return G::valid_timestamp(a.stamp()); });
	function<1>(g, "require_valid", [](Args a) { G::require_valid(a.stamp()); });
	function<1>(g, "days_before_year", [](Args a) { return G::days_before_year(a.year()); });
	function<2>(g, "month_start", [](Args a) { return G::month_start(a.month(), a.flag(1)); });
	function<2>(g, "month_length", [](Args a) { return G::month_length(a.month(), a.flag(1)); });
	function<3>(g, "try_midnight",
	            [](Args a) { return G::try_midnight(a.number(0), a.number(1), a.number(2)); });
	function<3>(g, "midnight", [](Args a) {
		const int y = a.year(), m = a.month(1), d = a.number(2);
		if (!G::try_midnight(y, m, d))
			throw Error("Invalid Gregorian date");
		return G::midnight(y, m, d);
	});
	function<1>(g, "year_unchecked", [](Args a) { return G::year_unchecked(a.checkedStamp()); });
	function<1>(g, "weekday_unchecked",
	            [](Args a) { return G::weekday_unchecked(a.checkedStamp()); });
	function<1>(g, "decode_unchecked", [](Args a) {
		const auto fields = G::decode_unchecked(a.checkedStamp());
		return std::array{fields.year, fields.month, fields.day, fields.ordinal};
	});
	function<1>(g, "encode_yyyymmdd", [](Args a) {
		const VALUE fields = a.values[0];
		Check_Type(fields, T_ARRAY);
		if (RARRAY_LEN(fields) != 4)
			rb_raise(rb_eArgError, "expected [year, month, day, ordinal]");
		const int year = integer(rb_ary_entry(fields, 0)), month = integer(rb_ary_entry(fields, 1));
		const int day = integer(rb_ary_entry(fields, 2)),
		          ordinal = integer(rb_ary_entry(fields, 3));
		if (!G::try_midnight(year, month, day))
			throw Error("Invalid Gregorian date");
		return G::encode_yyyymmdd({year, month, day, ordinal});
	});
	function<2>(g, "shift_days", [](Args a) {
		requireInteger(a.values[1]);
		return G::shift_days(a.stamp(), NUM2LL(a.values[1]));
	});
	function<2>(g, "shift_months", [](Args a) {
		int index = -1;
		auto stamp = G::shift_months(a.stamp(), a.number(1), index);
		return Handle{rb_ary_new_from_args(2, ULL2NUM(stamp), INT2NUM(index))};
	});
}

struct TimeHost {
	using Input = VALUE;
	using Output = VALUE;
	const VALUE *args;
	Input arg(int i) const { return args[i]; }
	bool nil(VALUE v) const { return NIL_P(v); }
	bool is_map(VALUE v) const { return RB_TYPE_P(v, T_HASH); }
	bool is_list(VALUE v) const { return RB_TYPE_P(v, T_ARRAY); }
	VALUE get(VALUE v, const char *key) const {
		if (!is_map(v))
			throw Error("Expected a hash with string keys");
		return protectedCall([&] { return rb_hash_lookup2(v, rb_utf8_str_new_cstr(key), Qnil); });
	}
	std::size_t size(VALUE v) const {
		if (!is_list(v))
			throw Error("Expected an array");
		return RARRAY_LEN(v);
	}
	VALUE item(VALUE v, std::size_t i) const { return rb_ary_entry(v, i); }
	void each(VALUE v, auto f) const {
		const auto n = size(v);
		for (std::size_t i = 0; i < n; ++i)
			f(item(v, i));
	}
	std::int64_t integer(VALUE v) const {
		std::int64_t n;
		protectedCall([&] {
			requireInteger(v);
			n = NUM2LL(v);
			return Qnil;
		});
		return n;
	}
	TimeStamp stamp(VALUE v) const {
		TimeStamp n;
		protectedCall([&] {
			n = timestamp(v);
			return Qnil;
		});
		return n;
	}
	double real(VALUE v) const {
		double n;
		protectedCall([&] {
			n = decimal(v);
			return Qnil;
		});
		return n;
	}
	bool boolean(VALUE v) const {
		if (v != Qtrue && v != Qfalse)
			throw Error("Expected a boolean");
		return v == Qtrue;
	}
	std::string text(VALUE v) const {
		if (!RB_TYPE_P(v, T_STRING))
			throw Error("Expected a string");
		return std::string(view(v));
	}
	VALUE none() const { return Qnil; }
	VALUE make(std::string_view s) const {
		return protectedCall([&] { return rb_utf8_str_new(s.data(), s.size()); });
	}
	template <class T>
	    requires std::is_arithmetic_v<T>
	VALUE make(T v) const {
		return protectedCall([&] { return result(v); });
	}
	VALUE list(std::size_t n, auto f) const {
		auto list = protectedCall([&] { return rb_ary_new_capa(n); });
		for (std::size_t i = 0; i < n; ++i) {
			auto v = f(i);
			protectedCall([&] { return rb_ary_push(list, v); });
		}
		return list;
	}
	VALUE map(std::initializer_list<std::pair<const char *, VALUE>> values) const {
		auto map = protectedCall([] { return rb_hash_new(); });
		for (auto [k, v] : values)
			protectedCall([&] { return rb_hash_aset(map, rb_utf8_str_new_cstr(k), v); });
		return map;
	}
};

static void time_scales(VALUE datetime) {
	VALUE timescale = rb_define_module_under(datetime, "TimeScale");
#define EFS_TIME(group, name, min, max)                                                            \
	function<min, max>(group, #name, [](Args a) {                                                  \
		Binding::TimeOperations<TimeHost> api{{a.values}, a.count};                                \
		return Handle{api.group##_##name()};                                                       \
	});
#include <EFSTimeScaleMethods.inc>
#undef EFS_TIME
}

extern "C" void Init_efs() {
	VALUE efs = rb_define_module("EFS");
	VALUE dt = rb_define_module_under(efs, "DateTime");
	errorClass = rb_define_class_under(efs, "Error", rb_eStandardError);
	rb_global_variable(&errorClass);
	termClass = rb_define_class_under(efs, "Term", rb_cObject);
	rb_global_variable(&termClass);
	constants(efs, dt);
	errors();
	terms();
	dates(dt);
	intervals(dt);
	internals(dt);
	time_scales(dt);
}
