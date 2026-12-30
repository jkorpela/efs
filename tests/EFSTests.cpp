/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSTests.cpp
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

#include <EFSDateTimeCalc.hpp>

#include <array>
#include <atomic>
#include <barrier>
#include <chrono>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

using EFS::Term;
using EFS::TimeStamp;
namespace DT = EFS::DateTime;
static constexpr TimeStamp firstDate = DT::MIN_DATETIME;
static constexpr TimeStamp lastDate = DT::MAX_DATETIME - DT::MAX_NANOSECOND;
static_assert(std::is_same_v<TimeStamp, unsigned long long>);

static void check(bool condition, std::string_view message) {
	if (!condition)
		throw std::runtime_error(std::string(message));
}

template <class F> static void rejects(F operation, std::string_view message) {
	try {
		operation();
	} catch (const EFS::Error &) {
		return;
	}
	throw std::runtime_error(std::string(message));
}

static void checkClose(double actual, double expected, std::string_view message) {
	check(std::abs(actual - expected) < 1e-12, message);
}

static void checkTimestampLayout() {
	static_assert(DT::DATE_PART == (TimeStamp{1} << 47));
	static_assert(!DT::Gregorian::valid_timestamp(DT::MAX_NANOSECOND)); // Day zero, valid clock.
	static_assert(DT::Gregorian::valid_timestamp(DT::MIN_DATETIME));
	static_assert(DT::Gregorian::valid_timestamp(DT::MAX_DATETIME));
	static_assert(!DT::Gregorian::valid_timestamp(DT::MAX_DATETIME + 1));
	static_assert(!DT::Gregorian::valid_timestamp(std::numeric_limits<TimeStamp>::max()));
	constexpr TimeStamp midnight = TimeStamp{45350} << 47;
	constexpr TimeStamp stamp = midnight | 45'045'123'000'000ULL;
	check(DT::make(2024, 2, 29, 12, 30, 45, 123) == stamp, "binary timestamp encoding");
	check(DT::date(stamp) == 45350 && DT::time(stamp) == 45'045'123 &&
	          DT::start_of_day(stamp) == midnight,
	      "binary timestamp decoding");

	// Exercise both sides of every second, minute and hour boundary on leap day.
	int y, m, d, hour, minute, second, ms;
	for (int elapsed = 0; elapsed < 86'400; ++elapsed) {
		for (int fraction : {0, 999}) {
			DT::get(midnight + (elapsed * 1'000 + fraction) * DT::NS_PER_MS, y, m, d, hour, minute,
			        second, ms);
			check(y == 2024 && m == 2 && d == 29 && hour == elapsed / 3600 &&
			          minute == elapsed / 60 % 60 && second == elapsed % 60 && ms == fraction,
			      "seven-field timestamp extraction");
		}
	}

	constexpr auto last = midnight | DT::MAX_NANOSECOND;
	constexpr auto next = TimeStamp{45351} << 47;
	static_assert(last < next);
	static_assert(DT::days_between(last, next) == 1);
	static_assert(DT::days_between(next, last) == -1);
	static_assert(DT::days_between(last, stamp) == 0);
	static_assert(DT::days_between(DT::MAX_DATETIME, DT::MIN_DATETIME) == 1 - DT::MAX_DATE);
	check(DT::add_nanoseconds(last, 1) == next && DT::add_nanoseconds(next, -1) == last,
	      "clock arithmetic must skip unused time bits");
	for (TimeStamp bad : {DT::MAX_NANOSECOND, DT::MAX_DATETIME + 1,
	                      std::numeric_limits<TimeStamp>::max()}) {
		check(!DT::is_valid_date(bad), "invalid packed timestamp accepted");
		rejects([&] { DT::Gregorian::require_valid(bad); }, "explicit range validation");
	}
	for (TimeStamp bad : {last + 1, midnight | 100'000'000'000'000ULL, next - 1}) {
		check(!DT::is_valid_date(bad), "unused time field accepted");
		rejects([&] { DT::Gregorian::require_valid(bad); }, "explicit timestamp validation");
		if constexpr (DT::timestamp_checks_enabled) {
			rejects([&] { DT::get(bad, y, m, d, hour, minute, second, ms); },
			        "seven-field extraction accepted an unused time field");
			rejects([&] { DT::week_day(bad); }, "weekday accepted an unused time field");
			rejects([&] { DT::is_weekend(bad); }, "weekend accepted an unused time field");
		} else {
			check(DT::week_day(bad) == DT::week_day(midnight), "unchecked weekday");
			check(DT::is_weekend(bad) == DT::is_weekend(midnight), "unchecked weekend");
		}
	}
}

static void checkNanoseconds() {
	const auto stamp = DT::make_ns(2024, 2, 29, 12, 30, 45, 123'456'789);
	check(DT::second(stamp) == 45 && DT::millisecond(stamp) == 123 &&
	          DT::microsecond(stamp) == 123456 && DT::nanosecond(stamp) == 123456789 &&
	          DT::time(stamp) == 45045123,
	      "fractional second extraction");
	for (const auto text : {"19000101T00:00:00.000000001", "20240229T12:30:45.123456",
	                        "20240229T12:30:45.123456789", "22581110T23:59:59.999999999"}) {
		const auto value = DT::parse(text);
		check(DT::to_s(value) == text, "lossless formatting");
	}
	for (const auto text : {"20240229T12:30:45.1234567890", "20240229T12:30:45.12345x",
	                        "20240229T12:30:45.12345678x"})
		rejects([&] { DT::parse(text); }, "accepted invalid fractional seconds");
	for (int ns : {-1, 1'000'000'000})
		rejects([&] { DT::make_ns(2024, 1, 1, 0, 0, 0, ns); }, "invalid nanosecond");
	const auto march = DT::date(20240301);
	check(DT::add_microseconds(march + 1, -1) == DT::date(20240229) + DT::MAX_NANOSECOND - 998 &&
	          DT::add_nanoseconds(march, -1) == DT::date(20240229) + DT::MAX_NANOSECOND,
	      "fractional borrow at midnight");
	check(DT::add_milliseconds(stamp, -1) == stamp - DT::NS_PER_MS &&
	          DT::add_seconds(stamp, 86400) == DT::add_days(stamp, 1) &&
	          DT::add_hours(stamp, -24) == DT::add_days(stamp, -1) &&
	          DT::add_minutes(stamp, 1440) == DT::add_days(stamp, 1) &&
	          DT::add_months(stamp, 1) == DT::make_ns(2024, 3, 29, 12, 30, 45, 123456789),
	      "preserve fractional nanoseconds");
	rejects([] { DT::add_nanoseconds(DT::MAX_DATETIME, 1); }, "nanosecond overflow");
	rejects([] { DT::add_nanoseconds(DT::MIN_DATETIME, -1); }, "nanosecond underflow");
	for (auto extreme : {INT64_MIN, INT64_MAX}) {
		rejects([&] { DT::add_microseconds(stamp, extreme); }, "microsecond overflow");
		rejects([&] { DT::add_nanoseconds(stamp, extreme); }, "nanosecond bounds");
	}
	check(DT::add_nanoseconds(DT::add_nanoseconds(firstDate, INT64_MAX), INT64_MIN + 1) ==
	          firstDate,
	      "64-bit offset round trip");
}

static void checkCivilDates() {
	using namespace std::chrono;
	const sys_days epoch{year{1900} / January / 1};
	check(DT::is_valid_date(DT::today()), "local calendar date is invalid");
	for (int i = DT::MIN_DATE; i <= DT::MAX_DATE; ++i) {
		const TimeStamp midnight = i * DT::DATE_PART;
		const TimeStamp timestamp = midnight + DT::MAX_NANOSECOND;
		int y, m, d, h, min, sec, ns;
		DT::get_ns(timestamp, y, m, d, h, min, sec, ns);
		check(DT::make_ns(y, m, d, h, min, sec, ns) == timestamp, "full-range get_ns round trip");
		const auto epochDay = epoch + days{DT::days_between(firstDate, timestamp)};
		const year_month_day reference{epochDay};
		int yy, mm, dd;
		DT::get_ymd(timestamp, yy, mm, dd);
		check(yy == int(reference.year()) && mm == int(unsigned(reference.month())) &&
		          dd == int(unsigned(reference.day())),
		      "timestamp does not match Gregorian calendar");
		check(DT::set_ymd(yy, mm, dd) == midnight, "timestamp failed the full-range round trip");
		check(DT::make_ns(yy, mm, dd, 23, 59, 59, 999'999'999) == timestamp &&
		          DT::year(timestamp) == yy && DT::month(timestamp) == mm &&
		          DT::day(timestamp) == dd,
		      "packed timestamp components disagree");
		check(DT::week_day(timestamp) == static_cast<int>(weekday{epochDay}.c_encoding()) + 1,
		      "weekday differs from chrono");
		check(DT::day_of_year(timestamp) ==
		          int((epochDay - sys_days{reference.year() / January / 1}).count() + 1),
		      "ordinal day differs");
	}

	check(!DT::is_leap_year(1900) && DT::is_leap_year(2000) && !DT::is_leap_year(2200),
	      "century leap-year calculation");
	check(DT::set_ymd(1900, 2, 29, false) == DT::INVALID_DATETIME, "invalid leap day accepted");
	check(DT::add_days(DT::set_ymd(2257, 12, 31), 1) == DT::date(2258, 1, 1),
	      "civil arithmetic stopped before the last supported year");
	check(DT::set_ymd(2258, 11, 10) == lastDate, "maximum calendar date disagrees");
	check(DT::make_ns(2258, 11, 10, 23, 59, 59, 999'999'999) == DT::MAX_DATETIME,
	      "maximum packed timestamp disagrees");
	check(DT::days_in_month(lastDate) == 30, "last calendar month unavailable");
	rejects([] { DT::last_date_in_month(lastDate); }, "last month overflow");
	rejects([] { DT::third_wednesday_of_month(lastDate); }, "last Wednesday overflow");
	rejects([] { DT::add_months(lastDate, 0, 11); }, "last target day overflow");
	rejects([] { DT::add_months(lastDate, 1); }, "December overflow");
	rejects([] { DT::add_months(firstDate, -1); }, "December underflow");
	rejects([] { (void)DT::year(0); }, "invalid timestamp decoded");
	rejects([] { (void)DT::add_days(lastDate, 1); }, "upper timestamp overflow");
	rejects([] { (void)DT::sub_days(firstDate, 1); }, "lower timestamp overflow");
	rejects([] { (void)DT::sub_months(firstDate, std::numeric_limits<int>::min()); },
	        "negation overflow");
	rejects([] { (void)DT::add_weeks(firstDate, std::numeric_limits<int>::max()); },
	        "week multiplication overflow");
	rejects([] { (void)DT::days_in_month(-1, 1); }, "invalid year index accepted");
	rejects([] { (void)DT::days_in_month(2024, 13); }, "invalid month index accepted");
}

static void checkParsingAndTerms() {
	const TimeStamp leap = DT::date(2024, 2, 29);
	const TimeStamp timestamp = EFS::DateTime::make(2024, 2, 29, 12, 30, 20, 123);
	const TimeStamp tomorrow = EFS::DateTime::make(2024, 3, 1, 12, 30, 20, 123);
	check(DT::add_days(timestamp, 1) == tomorrow, "calendar arithmetic lost the time of day");
	check(DT::set_ymd(2024, 2, 29) == leap, "civil dates did not produce midnight timestamps");
	check(DT::same_period(timestamp, leap, EFS::PERIOD_DAILY) &&
	          Term::fromDates(timestamp, leap).isZero(),
	      "same-day grouping used the time of day");
	check(DT::add_months(timestamp, 1, 31) == DT::make(2024, 3, 31, 12, 30, 20, 123),
	      "target-day month adjustment lost the time of day");
	for (const char *text :
	     {"20240229T12:30:20.123", " 20240229t12:30:20.123 ", "20240229 T12:30:20.123"})
		check(DT::parse(text) == timestamp, "timestamp parsing or normalization changed");
	check(DT::parse("19000101") == firstDate && DT::parse("22581110") == lastDate,
	      "compact dates at the limits");
	check(DT::parse("2258-11-10") == lastDate && DT::from_string("22581110") == lastDate,
	      "last civil date failed to parse");
	rejects([] { (void)DT::parse("22590101"); }, "unsupported year accepted");
	check(DT::make("2024-02-29") == leap && DT::date("20240229T12:30:20.123") == timestamp &&
	          DT::from_string("20240229T12:30:20.123") == timestamp,
	      "text entry points disagree");
	check(DT::first_date_in_month(timestamp) == DT::make(2024, 2, 1, 12, 30, 20, 123) &&
	          DT::last_date_in_month(timestamp) == timestamp &&
	          DT::third_wednesday_of_month(timestamp) == DT::make(2024, 2, 21, 12, 30, 20, 123),
	      "month boundaries lost time of day");
	check(DT::parse("22581110T23:59:59.999999999") == DT::MAX_DATETIME, "last nanosecond lost");
	for (const char *text :
	     {"20230229T12:30:20.123", "20240229T24:00:00.000", "20240229T12:60:20.123",
	      "20240229T12:30:60.123", "20240229T12:30:20.12x", "20240229T12:30:20:123"})
		rejects([&] { (void)DT::parse(text); }, "invalid timestamp accepted");
	check(DT::add_months(DT::make(2024, 1, 14, 1), 1, 31, true) == DT::make(2024, 1, 31, 1),
	      "nearest month-end did not consider the previous month");
	check(DT::add_months(lastDate + DT::MAX_NANOSECOND, 0, 31, true) ==
	          DT::date(22581031) + DT::MAX_NANOSECOND,
	      "nearest target exceeded the supported range");
	check(!DT::is_valid_date(leap + 90'000'000'000'000ULL),
	      "invalid timestamp nanoseconds accepted");
	for (const char *text : {"20240229", "2024-02-29", "29-Feb-2024", "29FEB2024", "02/29/2024",
	                         "29.02.2024", "29 February 2024", " 29Feb24 ", " 20240229 "})
		check(DT::parse(text) == leap, "supported date format did not parse");
	for (const char *text : {"", "0", "20240230", "2024-02-29-", "2024-02.29", "2024/02/",
	                         "20240229x", "900000000000000000000-02-29", "29-Febra-2024"})
		rejects([&] { (void)DT::parse(text); }, "invalid date text accepted");
	const auto may = DT::date(2024, 5, 1);
	check(DT::to_s(may, EFS::FORMAT_MATLAB) == "01-MAY-2024" &&
	          DT::to_string(may, DT::Format_Matlab) == "01-May-2024",
	      "May format changed");
	const std::array expected{"20240229",   "29-Feb-2024", "29Feb2024",
	                          "02/29/2024", "29/02/2024",  "29.02.2024"};
	for (std::size_t i = 0; i < expected.size(); ++i)
		check(DT::to_string(leap, static_cast<DT::DateFormat>(i)) == expected[i],
		      "date format contract changed");
	check(DT::parse("19000101") == firstDate, "epoch text did not round-trip");
	check(DT::day_of_week("") == 0 && DT::day_of_week("M") == 0,
	      "short weekday read past its input");
	check(DT::day_of_week("friday") == EFS::FRIDAY, "weekday abbreviation failed");
	const Term twoQuarters("Q02");
	check(twoQuarters.isQuarterly(), "quarterly term parse");
	checkClose(twoQuarters.getYears(), 0.5, "quarter term used integer division");
	checkClose(Term("Q03").getFrequency(), 4.0 / 3.0, "quarterly frequency used integer division");
	checkClose(Term("S03").getFrequency(), 2.0 / 3.0, "semiannual frequency used integer division");
	check(Term(EFS::PERIOD_MONTHLY, -1).getStep() == -1, "negative numeric step");
	check(Term("D00").getFrequency() == 0.0, "zero tenor divided by zero");
	check(Term("M03") == Term(EFS::PERIOD_MONTHLY, 3) && Term("M03") != Term("M04") &&
	          Term("M12") != Term("Y01"),
	      "terms compare by period and step");
	const TimeStamp first = DT::date(2024, 1, 10);
	const TimeStamp last = DT::date(2025, 1, 10);
	check(Term::fromDates(first, last).isYearly(), "annual period classification");
	check(DT::add_term(last, Term::fromDates(last, first)) == first,
	      "reverse term did not round-trip");
	rejects(
	    [] {
		    (void)DT::add_term(firstDate,
			                   Term(EFS::PERIOD_QUARTERLY, std::numeric_limits<int>::max()), 2);
	    },
	    "term multiplication overflow");
}

static void checkTermInference() {
	const auto start = DT::date(2024, 1, 15);
	const auto end = DT::date(2024, 4, 15);
	const auto inferred = Term::fromDates(start, end);
	check(inferred.isMonthly() && inferred.getStep() == 3 && inferred.toString() == "M03",
	      "three months must be inferred as M03");
	check(Term::from_dates(start, end).to_s() == "M03", "monthly interval code");
	const auto reverse = Term::fromDates(end, start);
	check(reverse.is_monthly() && reverse.step() == -3 && Term::add_term(end, reverse) == start,
	      "backward three-month interval");
	const Term quarter("Q01");
	check(quarter.isQuarterly() && quarter.to_s() == "Q01" &&
	          DT::add_term(start, quarter) == DT::add_term(start, inferred),
	      "explicit quarter and three calendar months");
	check(Term::from_dates(start, start).to_s() == "M00" &&
	          Term::fromDates(start, start).to_s() == "Z00",
	      "zero interval conventions");
	check(Term::fromDates(start, DT::date(2024, 7, 15)).to_s() == "S01",
	      "half year classification");
	check(Term::fromDates(start, DT::date(2024, 1, 22)).to_s() == "D07", "daily interval");
	checkClose(Term("Q03").frequency(), 4.0 / 3.0, "quarter frequency");
	checkClose(Term("S03").frequency(), 2.0 / 3.0, "half-year frequency");
	checkClose(quarter.years(), 0.25, "quarter fraction");
	checkClose(Term("S01").years(), 0.5, "half-year fraction");
	checkClose(Term(EFS::PERIOD_MONTHLY, -3).years(), -0.25, "negative month fraction");
	rejects([] { (void)Term(static_cast<EFS::Period>(-1), 1).years(); },
	        "invalid period used in year conversion");

	Term term;
	check(term.to_s() == "D00", "default term");
	term.setPeriod(EFS::PERIOD_MONTHLY);
	term.setStep(3);
	check(term.period() == EFS::PERIOD_MONTHLY && term.step() == 3, "term setters");
	term.set_period(EFS::PERIOD_WEEKLY);
	term.set_step(-2);
	check(term.isWeekly() && term.getStep() == -2 && term.isNegative(), "signed setters");

	constexpr auto low = std::numeric_limits<int>::min();
	constexpr auto high = std::numeric_limits<int>::max();
	check(Term::checked_term_offset(low) == low && Term::checked_term_offset(high) == high,
	      "term offset boundaries");
	rejects([] { (void)Term::checked_term_offset(low - 1LL); }, "term offset underflow");
	rejects([] { (void)Term::checked_term_offset(high + 1LL); }, "term offset overflow");
}

static void checkTermCodes() {
	for (const char unit : std::string_view("DWMQSY")) {
		for (int count = 0; count <= 99; ++count) {
			const std::string code{unit, static_cast<char>('0' + count / 10),
			                       static_cast<char>('0' + count % 10)};
			const Term term(code);
			check(term.getStep() == count && term.step() == count, "wrong term count");
			check(term.toString() == code && term.to_s() == code, "term code round trip");
			check(Term::fromStringPositiveStep(code).toString() == code &&
			          Term::from_string_positive_step(code).to_s() == code,
			      "positive term parser");
			std::stringstream stream;
			stream << term;
			check(stream.str() == code, "term stream output");
			Term parsed;
			stream >> parsed;
			check(stream && parsed.to_s() == code, "term stream input");
		}
	}
	check(Term("M03").is_monthly(), "months");
	check(Term("D07").isDaily() && Term("D07").is_daily(), "days");
	check(Term("Y10").isYearly() && Term("Y10").is_yearly(), "years");
	check(Term("Z00").isZero() && Term("Z00").is_zero(), "explicit zero");
	for (int i = EFS::PERIOD_NONE; i <= EFS::PERIOD_NIU; ++i) {
		const auto unit = static_cast<EFS::Period>(i);
		check(Term::period_from_string(Term::period_to_s(unit)) == unit &&
		          Term::periodFromString(Term::periodToString(unit)) == unit,
		      "period name round trip");
	}

	for (const std::string bad :
	     {"",    "M",    "M3",   "M003",  "M100",    "3M",  "03M",  "m03",
	      "M 3", " M03", "M03 ", "M03\n", "M0x",     "M+3", "+M03", "-M03",
	      "M-3", "NaN",  "None", "NIU",   "Monthly", "X03", "Z01",  "M999999999999999999999"}) {
		rejects([&] { (void)Term(bad); }, "Term accepted an invalid code");
		rejects([&] { (void)Term::fromString(bad); }, "fromString accepted an invalid code");
		rejects([&] { (void)Term::from_string(bad); }, "from_string accepted an invalid code");
		rejects([&] { (void)Term::fromStringPositiveStep(bad); },
		        "fromStringPositiveStep accepted an invalid code");
		rejects([&] { (void)Term::from_string_positive_step(bad); },
		        "from_string_positive_step accepted an invalid code");
	}

	std::istringstream invalid("m03 D7");
	Term parsed("D07");
	rejects([&] { invalid >> parsed; }, "lowercase period");
	rejects([&] { invalid >> parsed; }, "one-digit count");
	check(parsed.toString() == "D07", "bad input changed the destination");
	for (int count : {-1, 100, std::numeric_limits<int>::min(), std::numeric_limits<int>::max()}) {
		const Term term(EFS::PERIOD_DAILY, count);
		rejects([&] { (void)term.toString(); }, "unrepresentable count in toString");
		rejects([&] { (void)term.to_s(); }, "unrepresentable count in to_s");
	}
}

static void checkCivilIntervals() {
	using namespace EFS;
	// Direct integer division is the oracle. Include every date, midnight
	// crossings, odd millisecond fields, same-day calls and reversed dates.
	const auto first = DT::date(19010101);
	auto verify = [&](TimeStamp a, TimeStamp b) {
		const int n = static_cast<int>(b / DT::DATE_PART) - static_cast<int>(a / DT::DATE_PART);
		check(DT::days_between(a, b) == n, "elapsed days");
	};
	std::mt19937_64 rng(73);
	for (int i = DT::MIN_DATE; i <= DT::MAX_DATE; ++i) {
		const auto d = i * DT::DATE_PART;
		const auto t = d + DT::MAX_NANOSECOND;
		verify(d, t);
		if (i != DT::MAX_DATE)
			verify(t, d + DT::DATE_PART);
		verify(t, d + rng() % (DT::MAX_NANOSECOND + 1));
		verify(d + rng() % (DT::MAX_NANOSECOND + 1), (DT::MAX_DATE + 1 - i) * DT::DATE_PART);
	}
	verify(DT::MAX_DATETIME, DT::MIN_DATETIME);
	if constexpr (DT::timestamp_checks_enabled) {
		for (auto d : {TimeStamp{0}, DT::MIN_DATETIME - 1, first + DT::MAX_NANOSECOND + 1,
		               first + DT::DATE_PART - 1, DT::MAX_DATETIME + 1,
		               std::numeric_limits<TimeStamp>::max()}) {
			rejects([&] { DT::Gregorian::require_valid(d); }, "invalid timestamp");
		}
	}
}

static void checkFastPaths() {
	using namespace EFS;
	check(DT::parse("2000-02-29") == DT::date(2000, 2, 29), "leap century");
	check(DT::parse(" 20240229 ") == DT::parse("2024-02-29"), "compact and ISO dates");
	for (auto bad : {"1900-02-29", "2024-0x-29", "19000229", "2024-13-01", "2259-01-01",
	                 "2258-11-11", "1899-12-31", "0000-02-29"})
		rejects([&] { DT::parse(bad); }, "invalid fixed-width date");
}

int main() {
	try {
		checkTimestampLayout();
		checkNanoseconds();
		checkCivilDates();
		checkCivilIntervals();
		checkFastPaths();
		checkParsingAndTerms();
		checkTermInference();
		checkTermCodes();
		std::cout << "EFS checks passed for " << DT::days_between(firstDate, lastDate) + 1
		          << " civil dates, parsing and arithmetic\n";
	} catch (const EFS::Error &error) {
		std::cerr << error.why() << '\n';
		return 1;
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
