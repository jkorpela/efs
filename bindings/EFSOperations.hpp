/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSOperations.hpp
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

#pragma once

#include <EFSDateTimeCalc.hpp>
#include <array>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

// Shared overload selection for the native language adapters. A Reader provides
// checked host conversions. Civil arithmetic stays in libefs.
namespace EFS::Binding {
namespace DT = EFS::DateTime;
namespace G = DT::Gregorian;

struct InvalidType : std::invalid_argument {
	using std::invalid_argument::invalid_argument;
};

inline void arity(int count, int min, int max) {
	if (count < min || count > max)
		throw InvalidType("wrong argument count");
}

inline int narrow(std::int64_t value) {
	if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
		throw std::out_of_range("integer exceeds the native range");
	return static_cast<int>(value);
}

inline Term checkedTerm(int period, int step) {
	if (period < PERIOD_NONE || period > PERIOD_NIU)
		throw std::out_of_range("invalid period");
	return Term(static_cast<Period>(period), step);
}

template <class Reader> struct Operations {
	struct Args : Reader {
		int count;
		int number(int i, int fallback = 0) const {
			return i < count ? narrow(this->integer(i)) : fallback;
		}
		bool flag(int i, bool fallback = false) const {
			if (i >= count)
				return fallback;
			if (!this->boolean(i))
				throw InvalidType("expected a boolean");
			return this->truth(i);
		}
		int bounded(int i, int low, int high) const {
			const int n = number(i);
			if (n < low || n > high)
				throw std::out_of_range("argument outside supported range");
			return n;
		}
		Period period(int i) const { return static_cast<Period>(bounded(i, 0, PERIOD_NIU)); }
		int month(int i = 0) const { return bounded(i, 1, 12); }
		int year(int i = 0) const { return bounded(i, DT::MIN_YEAR, DT::MAX_YEAR); }

		TimeStamp checkedStamp() const {
			const auto value = this->stamp();
			G::require_valid(value);
			return value;
		}
	};
	template <bool ViaTerm> static TimeStamp addTerm(Args a) {
		const TimeStamp start = a.stamp();
		const auto &interval = a.term(1);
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
			throw InvalidType("incomplete term adjustment");
		}
	}

	static auto datetime_make_ns(Args a) {
		return DT::make_ns(a.number(0), a.number(1), a.number(2), a.number(3), a.number(4),
		                   a.number(5), a.number(6));
	}

	static auto datetime_make(Args a) {
		if (a.count == 1)
			return DT::make(a.text());
		arity(a.count, 3, 8);
		return DT::make(a.number(0), a.number(1), a.number(2), a.number(3), a.number(4),
		                a.number(5), a.number(6), a.flag(7, true));
	}

	static auto datetime_date(Args a) {
		if (a.count == 1 && a.string())
			return DT::date(a.text());
		if (a.count == 1 && a.stamp() >= DT::MIN_DATETIME)
			return static_cast<TimeStamp>(DT::date(a.stamp()));
		if (a.count <= 2)
			return DT::date(a.number(0), a.flag(1, true));
		return DT::date(a.number(0), a.number(1), a.number(2), a.flag(3, true));
	}

	static auto datetime_day_number(Args a) { return DT::date(a.stamp()); }

	static auto datetime_set_ymd(Args a) {
		return DT::set_ymd(a.number(0), a.number(1), a.number(2), a.flag(3, true));
	}

	static auto datetime_get_ymd(Args a) {
		std::array<int, 3> fields;
		DT::get_ymd(a.stamp(), fields[0], fields[1], fields[2]);
		return fields;
	}

	static auto datetime_from_yyyymmdd(Args a) {
		return DT::from_YYYYMMDD(a.number(0), a.flag(1, true));
	}

	static auto datetime_parse(Args a) { return DT::parse(a.text()); }

	static auto datetime_from_string(Args a) { return DT::from_string(a.text()); }

	static auto datetime_to_string(Args a) {
		if (a.count == 1)
			return DT::to_string(a.stamp());
		return DT::to_string(a.stamp(), static_cast<DT::DateFormat>(
		                                    a.bounded(1, DT::Format_Summit, DT::Format_Finnish)));
	}

	static auto datetime_today(Args) { return DT::today(); }

	static auto datetime_now(Args) { return DT::now(); }

	static auto datetime_days_between(Args a) { return DT::days_between(a.stamp(), a.stamp(1)); }

	static auto datetime_day_of_year(Args a) {
		if (a.count == 1)
			return DT::day_of_year(a.stamp());
		arity(a.count, 3, 3);
		return DT::day_of_year(a.number(0), a.number(1), a.number(2));
	}

	static auto datetime_is_valid_date(Args a) {
		if (a.count == 1)
			return DT::is_valid_date(a.stamp());
		arity(a.count, 3, 3);
		return DT::is_valid_date(a.number(0), a.number(1), a.number(2));
	}

	static auto datetime_days_in_month(Args a) {
		return a.count == 1 ? DT::days_in_month(a.stamp())
		                    : DT::days_in_month(a.number(0), a.number(1));
	}

	static auto datetime_month_length(Args a) { return DT::month_length(a.month(), a.flag(1)); }

	static auto datetime_month_offset(Args a) { return DT::month_offset(a.month(), a.flag(1)); }

	static auto datetime_year_offset(Args a) { return DT::year_offset(a.year()); }

	static auto datetime_is_day_in_month(Args a) {
		return DT::is_day_in_month(a.number(0), a.number(1), a.number(2));
	}

	static auto datetime_is_end_of_february(Args a) {
		return DT::is_end_of_february(a.number(0), a.number(1), a.number(2));
	}

	static auto datetime_day_of_week(Args a) { return DT::day_of_week(a.text()); }

	static auto datetime_start_of_day(Args a) { return DT::start_of_day(a.stamp()); }

	static auto datetime_time(Args a) { return DT::time(a.stamp()); }

	static auto datetime_year(Args a) { return DT::year(a.stamp()); }

	static auto datetime_month(Args a) { return DT::month(a.stamp()); }

	static auto datetime_day(Args a) { return DT::day(a.stamp()); }

	static auto datetime_hour(Args a) { return DT::hour(a.stamp()); }

	static auto datetime_minute(Args a) { return DT::minute(a.stamp()); }

	static auto datetime_second(Args a) { return DT::second(a.stamp()); }

	static auto datetime_microsecond(Args a) { return DT::microsecond(a.stamp()); }

	static auto datetime_nanosecond(Args a) { return DT::nanosecond(a.stamp()); }

	static auto datetime_millisecond(Args a) { return DT::millisecond(a.stamp()); }

	static auto datetime_weekday(Args a) { return DT::weekday(a.stamp()); }

	static auto datetime_day_of_month(Args a) { return DT::day_of_month(a.stamp()); }

	static auto datetime_last_date_in_month(Args a) { return DT::last_date_in_month(a.stamp()); }

	static auto datetime_first_date_in_month(Args a) { return DT::first_date_in_month(a.stamp()); }

	static auto datetime_is_weekend(Args a) { return DT::is_weekend(a.stamp()); }

	static auto datetime_is_week_day(Args a) { return DT::is_week_day(a.stamp()); }

	static auto datetime_week_day(Args a) { return DT::week_day(a.stamp()); }

	static auto datetime_third_wednesday_of_month(Args a) {
		return DT::third_wednesday_of_month(a.stamp());
	}

	static auto datetime_to_yyyymmdd(Args a) { return DT::to_YYYYMMDD(a.stamp()); }

	static auto datetime_day_of_week_short_name(Args a) {
		return DT::day_of_week_short_name(a.number(0));
	}

	static auto datetime_day_of_week_name(Args a) { return DT::day_of_week_name(a.number(0)); }

	static auto datetime_day_of_week_name_upper(Args a) { return DT::day_of_weekName(a.number(0)); }

	static auto datetime_easter_monday(Args a) { return DT::easter_monday(a.number(0)); }

	static auto datetime_is_leap_year(Args a) { return DT::is_leap_year(a.number(0)); }

	static auto datetime_little_year(Args a) { return DT::little_year(a.number(0)); }

	static auto datetime_big_year(Args a) { return DT::big_year(a.number(0)); }

	static auto datetime_add_microseconds(Args a) {
		return DT::add_microseconds(a.stamp(), a.integer(1));
	}

	static auto datetime_add_nanoseconds(Args a) {
		return DT::add_nanoseconds(a.stamp(), a.integer(1));
	}

	static auto datetime_add_milliseconds(Args a) {
		return DT::add_milliseconds(a.stamp(), a.number(1));
	}

	static auto datetime_add_seconds(Args a) { return DT::add_seconds(a.stamp(), a.number(1)); }

	static auto datetime_add_minutes(Args a) { return DT::add_minutes(a.stamp(), a.number(1)); }

	static auto datetime_add_hours(Args a) { return DT::add_hours(a.stamp(), a.number(1)); }

	static auto datetime_non_leap_days(Args a) { return DT::non_leap_days(a.stamp(), a.stamp(1)); }

	static auto datetime_same_period(Args a) {
		return DT::same_period(a.stamp(), a.stamp(1), a.period(2));
	}

	static auto datetime_add_days(Args a) { return DT::add_days(a.stamp(), a.number(1)); }

	static auto datetime_sub_days(Args a) { return DT::sub_days(a.stamp(), a.number(1)); }

	static auto datetime_add_weeks(Args a) {
		return DT::add_weeks(a.stamp(), a.number(1), a.number(2), a.flag(3));
	}

	static auto datetime_sub_weeks(Args a) {
		return DT::sub_weeks(a.stamp(), a.number(1), a.number(2), a.flag(3));
	}

	static auto datetime_add_months(Args a) {
		return DT::add_months(a.stamp(), a.number(1), a.number(2), a.flag(3));
	}

	static auto datetime_sub_months(Args a) {
		return DT::sub_months(a.stamp(), a.number(1), a.number(2), a.flag(3));
	}

	static auto datetime_add_years(Args a) {
		return DT::add_years(a.stamp(), a.number(1), a.number(2), a.flag(3));
	}

	static auto datetime_sub_years(Args a) {
		return DT::sub_years(a.stamp(), a.number(1), a.number(2), a.flag(3));
	}

	static auto datetime_add_term(Args a) { return addTerm<false>(a); }

	static auto term_to_stream(Args a) {
		const auto &t = a.term(0);
		std::ostringstream out;
		out << t;
		return out.str();
	}

	static auto term_from_stream(Args a) {
		std::istringstream in(a.text());
		Term t;
		if (!(in >> t))
			throw Error("Missing term in stream");
		return t;
	}

	static auto term_same_period(Args a) {
		return Term::same_period(a.stamp(), a.stamp(1), a.period(2));
	}

	static auto term_add_term(Args a) { return addTerm<true>(a); }

	static auto term_period(Args a) { return a.term(0).period(); }

	static auto term_step(Args a) { return a.term(0).step(); }

	static auto term_frequency(Args a) { return a.term(0).frequency(); }

	static auto term_years(Args a) { return a.term(0).years(); }

	static auto term_get_period(Args a) { return a.term(0).getPeriod(); }

	static auto term_get_step(Args a) { return a.term(0).getStep(); }

	static auto term_get_frequency(Args a) { return a.term(0).getFrequency(); }

	static auto term_get_years(Args a) { return a.term(0).getYears(); }

	static auto term_is_negative(Args a) { return a.term(0).isNegative(); }

	static auto term_is_daily(Args a) { return a.term(0).isDaily(); }

	static auto term_is_weekly(Args a) { return a.term(0).isWeekly(); }

	static auto term_is_monthly(Args a) { return a.term(0).isMonthly(); }

	static auto term_is_yearly(Args a) { return a.term(0).isYearly(); }

	static auto term_is_zero(Args a) { return a.term(0).isZero(); }

	static auto term_is_semi_annual(Args a) { return a.term(0).isSemiAnnual(); }

	static auto term_is_quarterly(Args a) { return a.term(0).isQuarterly(); }

	static auto term_to_string(Args a) { return a.term(0).toString(); }

	static auto term_from_string(Args a) { return Term::fromString(a.text()); }

	static auto term_from_string_positive_step(Args a) {
		return Term::fromStringPositiveStep(a.text());
	}

	static auto term_period_from_string(Args a) { return Term::periodFromString(a.text()); }

	static auto term_period_to_s(Args a) { return Term::period_to_s(a.period(0)); }

	static auto term_period_to_string(Args a) { return Term::periodToString(a.period(0)); }

	static auto term_from_dates(Args a) { return Term::from_dates(a.stamp(), a.stamp(1)); }

	static auto term_infer_from_dates(Args a) { return Term::fromDates(a.stamp(), a.stamp(1)); }

	static auto gregorian_leap(Args a) { return G::leap(a.number(0)); }

	static auto gregorian_valid_timestamp(Args a) { return G::valid_timestamp(a.stamp()); }

	static auto gregorian_require_valid(Args a) { G::require_valid(a.stamp()); }

	static auto gregorian_days_before_year(Args a) { return G::days_before_year(a.year()); }

	static auto gregorian_month_start(Args a) { return G::month_start(a.month(), a.flag(1)); }

	static auto gregorian_month_length(Args a) { return G::month_length(a.month(), a.flag(1)); }

	static auto gregorian_try_midnight(Args a) {
		return G::try_midnight(a.number(0), a.number(1), a.number(2));
	}

	static auto gregorian_midnight(Args a) {
		const int y = a.year(), m = a.month(1), d = a.number(2);
		if (!G::try_midnight(y, m, d))
			throw Error("Invalid Gregorian date");
		return G::midnight(y, m, d);
	}

	static auto gregorian_year_unchecked(Args a) { return G::year_unchecked(a.checkedStamp()); }

	static auto gregorian_weekday_unchecked(Args a) {
		return G::weekday_unchecked(a.checkedStamp());
	}

	static auto gregorian_decode_unchecked(Args a) {
		const auto fields = G::decode_unchecked(a.checkedStamp());
		return std::array{fields.year, fields.month, fields.day, fields.ordinal};
	}

	static auto datetime_get_ns(Args a) {
		int y, m, d, h, minute, s, ns;
		DT::get_ns(a.stamp(), y, m, d, h, minute, s, ns);
		return std::array{y, m, d, h, minute, s, ns};
	}

	static auto datetime_get(Args a) {
		int y, m, d, h, minute, s, ms;
		switch (a.number(1, 7)) {
		case 3:
			DT::get(a.stamp(), y, m, d);
			return std::vector<int>{y, m, d};
		case 7:
			DT::get(a.stamp(), y, m, d, h, minute, s, ms);
			return std::vector<int>{y, m, d, h, minute, s, ms};
		default:
			throw std::invalid_argument("get expects 3 or 7 fields");
		}
	}

	static auto datetime_to_s(Args a) {
		const auto stamp = a.stamp();
		if (a.count == 1)
			return DT::to_s(stamp);
		return DT::to_s(stamp, static_cast<Format>(a.bounded(1, FORMAT_SUMMIT, FORMAT_DATETIME)));
	}

	static auto gregorian_encode_yyyymmdd(Args a) {
		auto fields = a.fields(0);
		if (fields.size() != 4)
			throw std::invalid_argument("expected four calendar fields");
		if (!G::try_midnight(fields[0], fields[1], fields[2]))
			throw Error("Invalid Gregorian date");
		return G::encode_yyyymmdd({fields[0], fields[1], fields[2], fields[3]});
	}

	static auto gregorian_shift_days(Args a) { return G::shift_days(a.stamp(), a.integer(1)); }

	static auto gregorian_shift_months(Args a) {
		int index = -1;
		const auto stamp = G::shift_months(a.stamp(), a.number(1), index);
		return std::pair{stamp, index};
	}

	static auto term_new(Args a) {
		if (a.count == 0)
			return Term();
		if (a.count == 1 && a.string())
			return Term(a.text());
		if (a.count == 1 && !a.isInteger(0))
			return Term(a.term(0));
		return Term(a.period(0), a.number(1, 1));
	}

	static auto term_initialize_copy(Args a) {
		const Term source = a.term(0);
		return Term(source);
	}

	static auto term_replace(Args a) {
		auto dest = a.term(0);
		dest = a.term(1);
		return dest;
	}

	static auto term_to_s(Args a) { return a.term(0).to_s(); }

	static auto term_checked_term_offset(Args a) { return Term::checked_term_offset(a.integer(0)); }

	static auto term_set_period(Args a) {
		auto t = a.term(0);
		t.setPeriod(a.period(1));
		return t;
	}

	static auto term_period_assignment(Args a) {
		auto t = a.term(0);
		t.set_period(a.period(1));
		return t;
	}

	static auto term_set_step(Args a) {
		auto t = a.term(0);
		t.setStep(a.number(1));
		return t;
	}

	static auto term_step_assignment(Args a) {
		auto t = a.term(0);
		t.set_step(a.number(1));
		return t;
	}

	static auto error_new(Args a) { return a.count == 0 ? Error().why() : Error(a.text()).why(); }

	static auto error_from_stream(Args a) {
		std::ostringstream out;
		out << a.text();
		return Error(out).why();
	}

	static auto error_why(Args a) { return Error(a.text()).why(); }

	static auto error_to_s(Args a) { return Error(a.text()).to_s(); }

	static auto error_to_char(Args a) { return std::string(Error(a.text()).toChar()); }
};
} // namespace EFS::Binding
