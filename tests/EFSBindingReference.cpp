/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSBindingReference.cpp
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

// A separate process invokes libefs directly. Emit a key and a JSON scalar or
// array per line, retaining enough precision to round-trip every double.
#include <EFSDateTimeCalc.hpp>
#include <EFSTimeScale.hpp>

#include <array>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>

using namespace EFS;
namespace D = EFS::DateTime;
namespace G = EFS::DateTime::Gregorian;

// Escape control bytes as JSON, including embedded zeros in diagnostics.
static void value(std::string_view text) {
	constexpr char hex[] = "0123456789abcdef";
	std::cout << '"';
	for (const unsigned char c : text) {
		if (c < 32) {
			std::cout << "\\u00" << hex[c >> 4] << hex[c & 15];
		} else {
			if (c == '"' || c == '\\')
				std::cout << '\\';
			std::cout << c;
		}
	}
	std::cout << '"';
}

static void value(std::nullptr_t) { std::cout << "null"; }

template <class T>
    requires(std::is_arithmetic_v<T> || std::is_enum_v<T>)
static void value(T v) {
	std::cout << v;
}

template <class T, std::size_t N> static void value(const std::array<T, N> &items);
namespace TS = EFS::DateTime::TimeScale;

static void value(TS::Epoch e) {
	std::cout << "{\"scale\":";
	value(TS::scale_name(e.scale));
	std::cout << ",\"stamp\":" << e.stamp << ",\"leap_second\":" << e.leap_second << "}";
}

static void value(const TS::JulianDate &d) {
	std::cout << "{\"scale\":";
	value(TS::scale_name(d.scale));
	std::cout << ",\"origin\":";
	value(std::string_view(d.origin == TS::Origin::JD ? "JD" : "MJD"));
	std::cout << ",\"day\":" << d.day << ",\"fraction\":" << d.fraction << "}";
}

static void value(const TS::Interval &d) {
	std::cout << "[" << d.seconds << "," << d.nanoseconds << "]";
}
static void value(const TS::GpsWeek &g) {
	std::cout << "[" << g.week << "," << g.nanoseconds_of_week << "]";
}
template <class T, std::size_t N> static void value(const std::array<T, N> &items) {
	std::cout << '[';
	for (std::size_t i = 0; i < N; ++i) {
		if (i)
			std::cout << ',';
		value(items[i]);
	}
	std::cout << ']';
}

template <class T> static void emit(const std::string &key, const T &item) {
	std::cout << key << '\t';
	value(item);
	std::cout << '\n';
}

template <class F> static void rejection(const char *key, F call) {
	try {
		call();
	} catch (const Error &error) {
		emit(key, error.why());
		return;
	}
	throw std::runtime_error(std::string(key) + " unexpectedly accepted");
}

static void clockReadings() {
	emit("today", D::today());
	emit("now", D::now());
}

static void defaults() {
	const auto trade = D::date(2024, 2, 29);
	emit("make.default", D::make(2024, 2, 29));
	emit("make.unchecked", D::make(2023, 2, 29, 0, 0, 0, 0, false));
	emit("date.unchecked", D::date(20230229, false));
	emit("set_ymd.unchecked", D::set_ymd(2023, 2, 29, false));
	emit("to_string.default", D::to_string(trade));
	emit("months.default", D::add_months(trade, 1));
	emit("months.clamp", D::add_months(trade, 1, 31, false));
	emit("make.latest", D::make(2258, 11, 10, 23, 59, 59, 999));
	emit("day_number.first", D::date(D::MIN_DATETIME));
}

static void timestamps() {
	const auto stamp = D::make(2024, 2, 29, 12, 30, 45, 123);
	emit("make.fields", stamp);
	emit("make", D::make("29-Feb-2024"));
	emit("date.string", D::date("2024-02-29"));
	emit("date.fields", D::date(2024, 2, 29));
	emit("date.integer", D::date(20240229));
	emit("date.timestamp", D::date(stamp));
	emit("day_number", D::date(stamp));
	emit("parse", D::parse("20240229T12:30:45.123"));
	emit("from_string", D::from_string("29-Feb-2024"));
	emit("from_yyyymmdd", D::from_yyyymmdd(20240229));
	emit("from_yyyymmdd.compat", D::from_YYYYMMDD(20240229));
	emit("set_ymd", D::set_ymd(2024, 2, 29));
	emit("to_yyyymmdd", D::to_yyyymmdd(stamp));
	emit("to_yyyymmdd.compat", D::to_YYYYMMDD(stamp));
	emit("start_of_day", D::start_of_day(stamp));
	emit("time", D::time(stamp));
	emit("year", D::year(stamp));
	emit("month", D::month(stamp));
	emit("day", D::day(stamp));
	emit("hour", D::hour(stamp));
	emit("minute", D::minute(stamp));
	emit("second", D::second(stamp));
	emit("millisecond", D::millisecond(stamp));
	const auto precise = D::make_ns(2024, 2, 29, 12, 30, 45, 123456789);
	emit("make_ns", precise);
	emit("microsecond", D::microsecond(precise));
	emit("nanosecond", D::nanosecond(precise));
	emit("add_nanoseconds", D::add_nanoseconds(precise, 5000000001LL));
	emit("add_microseconds", D::add_microseconds(precise, -5000000001LL));
	emit("weekday", D::weekday(stamp));
	emit("day_of_month", D::day_of_month(stamp));
	emit("first_date_in_month", D::first_date_in_month(stamp));
	emit("last_date_in_month", D::last_date_in_month(stamp));
	emit("third_wednesday_of_month", D::third_wednesday_of_month(stamp));
	emit("is_weekend", D::is_weekend(stamp));
	emit("is_week_day", D::is_week_day(stamp));
	emit("week_day", D::week_day(stamp));
	emit("to_s.short", D::to_s(stamp));
	emit("to_s.full", D::to_s(stamp, FORMAT_DATETIME));
	emit("to_string", D::to_string(stamp, D::Format_Finnish));
	int y, m, d, hour, minute, second, ms;
	D::get_ymd(stamp, y, m, d);
	emit("get_ymd", std::array{y, m, d});
	D::get(stamp, y, m, d);
	emit("get.short", std::array{y, m, d});
	D::get(stamp, y, m, d, hour, minute, second, ms);
	emit("get.full", std::array{y, m, d, hour, minute, second, ms});
	int ns;
	D::get_ns(precise, y, m, d, hour, minute, second, ns);
	emit("get_ns", std::array{y, m, d, hour, minute, second, ns});
}

static void calendar_fields() {
	const auto stamp = D::make(2024, 2, 29, 12, 30, 45, 123);
	emit("day_of_year.stamp", D::day_of_year(stamp));
	emit("day_of_year.fields", D::day_of_year(2024, 2, 29));
	emit("days_in_month.stamp", D::days_in_month(stamp));
	emit("days_in_month.fields", D::days_in_month(2024, 2));
	emit("is_valid_date.stamp", D::is_valid_date(stamp));
	emit("is_valid_date.fields", D::is_valid_date(2024, 2, 29));
	emit("month_length", D::month_length(2, true));
	emit("month_offset", D::month_offset(3, true));
	emit("year_offset", D::year_offset(2024));
	emit("little_year", D::little_year(2024));
	emit("big_year", D::big_year(24));
	emit("is_leap_year", D::is_leap_year(2024));
	emit("is_day_in_month", D::is_day_in_month(2023, 2, 29));
	emit("is_end_of_february", D::is_end_of_february(2024, 2, 29));
	emit("easter_monday", D::easter_monday(2024));
	emit("day_of_week", D::day_of_week("Thursday"));
	emit("day_of_week_short_name", D::day_of_week_short_name(THURSDAY));
	emit("day_of_week_name", D::day_of_week_name(THURSDAY));
	emit("day_of_week_name_upper", D::day_of_weekName(THURSDAY));
}

static void arithmetic() {
	const auto stamp = D::make(2024, 2, 29, 12, 30, 45, 123);
	emit("add_milliseconds", D::add_milliseconds(stamp, -123));
	emit("add_seconds", D::add_seconds(stamp, -123));
	emit("add_minutes", D::add_minutes(stamp, -123));
	emit("add_hours", D::add_hours(stamp, -123));
	emit("add_days.plain", D::add_days(stamp, 2));
	emit("sub_days.plain", D::sub_days(stamp, 2));
	emit("add_weeks.plain", D::add_weeks(stamp, 2, FRIDAY, true));
	emit("sub_weeks.plain", D::sub_weeks(stamp, 2, FRIDAY, true));
	emit("add_months.plain", D::add_months(stamp, 2, 31, false));
	emit("sub_months.plain", D::sub_months(stamp, 2, 31, false));
	emit("add_years.plain", D::add_years(stamp, 2, 31, false));
	emit("sub_years.plain", D::sub_years(stamp, 2, 31, false));
	const Term interval("M03");
	emit("add_term.0", D::add_term(stamp, interval));
	emit("add_term.1", D::add_term(stamp, interval, 2));
	emit("add_term.2", D::add_term(stamp, interval, 2, 31, false));
	const auto start = D::date(20240101), end = D::date(20240701);
	emit("days_between", D::days_between(start, end));
	emit("non_leap_days", D::non_leap_days(start, end));
	emit("same_period", D::same_period(stamp, D::add_days(stamp, 7), PERIOD_MONTHLY));
}

static void terms() {
	emit("defaultTerm", Term().to_s());
	emit("numericTerm", Term(PERIOD_SEMIANNUAL).to_s());
	Term interval("M03");
	emit("period", interval.period());
	emit("step", interval.step());
	emit("frequency", interval.frequency());
	emit("years", interval.years());
	emit("get_period", interval.getPeriod());
	emit("get_step", interval.getStep());
	emit("get_frequency", interval.getFrequency());
	emit("get_years", interval.getYears());
	emit("to_s", interval.to_s());
	emit("term.to_string", interval.toString());
	emit("copy", Term(interval).to_s());
	Term duplicate(interval);
	duplicate.set_period(PERIOD_YEARLY);
	emit("term.period_assignment", duplicate.to_s());
	duplicate.set_step(10);
	emit("term.step_assignment", duplicate.to_s());
	emit("term.original", interval.to_s());
	Term second;
	second = interval;
	emit("assignment", second.to_s());
	second.set_period(PERIOD_WEEKLY);
	emit("set_period", second.to_s());
	second.set_step(-2);
	emit("set_step", second.step());
	emit("is_negative.compat", second.isNegative());
	emit("is_negative", second.is_negative());
	second.setPeriod(PERIOD_YEARLY);
	emit("set_period.compat", second.period());
	second.setStep(10);
	emit("set_step.compat", second.to_s());
	emit("is_daily", Term("D07").is_daily());
	emit("is_daily.compat", Term("D07").isDaily());
	emit("is_weekly", Term("W02").is_weekly());
	emit("is_weekly.compat", Term("W02").isWeekly());
	emit("is_monthly", Term("M03").is_monthly());
	emit("is_monthly.compat", Term("M03").isMonthly());
	emit("is_yearly", Term("Y01").is_yearly());
	emit("is_yearly.compat", Term("Y01").isYearly());
	emit("is_zero", Term("Z00").is_zero());
	emit("is_zero.compat", Term("Z00").isZero());
	emit("is_semi_annual", Term("S01").is_semi_annual());
	emit("is_semi_annual.compat", Term("S01").isSemiAnnual());
	emit("is_quarterly", Term("Q01").is_quarterly());
	emit("is_quarterly.compat", Term("Q01").isQuarterly());
	emit("term.from_string", Term::from_string("M03").to_s());
	emit("from_string_positive_step", Term::from_string_positive_step("M03").to_s());
	emit("term.from_string.compat", Term::fromString("M03").to_s());
	emit("from_string_positive_step.compat", Term::fromStringPositiveStep("M03").to_s());
	emit("period_to_s", Term::period_to_s(PERIOD_MONTHLY));
	emit("period_from_string", Term::period_from_string("Monthly"));
	emit("period_to_string", Term::periodToString(PERIOD_QUARTERLY));
	emit("period_from_string.compat", Term::periodFromString("Quarterly"));
	emit("checked_term_offset", Term::checked_term_offset(-2147483648));
	const auto trade = D::date(20240115), payment = D::date(20250115);
	emit("from_dates", Term::from_dates(trade, payment).to_s());
	emit("infer_from_dates", Term::fromDates(trade, payment).to_s());
	emit("term.same_period", Term::same_period(trade, payment, PERIOD_MONTHLY));
	emit("term.add_term.0", Term::add_term(trade, interval));
	emit("term.add_term.1", Term::add_term(trade, interval, 2));
	emit("term.add_term.2", Term::add_term(trade, interval, 2, 31, false));
	std::stringstream record;
	record << interval;
	emit("write_term", record.str());
	record >> second;
	emit("read_term", second.to_s());
}

static void diagnostics() {
	emit("error.default", Error().why());
	emit("error.specific", Error("Missing trade date").to_s());
	std::ostringstream os;
	os << "Invalid row " << 7;
	const Error error(os);
	emit("error.stream", error.toChar());
	emit("error.stream_message", error.why());
	const Error embedded(std::string("a\0b", 3));
	emit("error.embedded", embedded.why());
	emit("error.c_string", embedded.toChar());
	rejection("badDate", [] { D::date(20240230); });
	rejection("badTerm", [] { Term("3M"); });
}

static void gregorian() {
	const auto stamp = D::date(20240229);
	emit("leap", G::leap(2024));
	emit("days_before_year", G::days_before_year(2024));
	emit("month_start", G::month_start(3, true));
	emit("gregorian.month_length", G::month_length(2, true));
	emit("midnight", G::midnight(2024, 2, 29));
	emit("try_midnight", G::try_midnight(2023, 2, 29));
	emit("valid_timestamp", G::valid_timestamp(stamp));
	G::require_valid(stamp);
	emit("require_valid", nullptr);
	rejection("require_valid.invalid", [] { G::require_valid(D::INVALID_DATETIME); });
	emit("year_unchecked", G::year_unchecked(stamp));
	emit("weekday_unchecked", G::weekday_unchecked(stamp));
	emit("shift_days", G::shift_days(stamp, -42));
	const auto f = G::decode_unchecked(stamp);
	emit("decode_unchecked", std::array{f.year, f.month, f.day, f.ordinal});
	emit("encode_yyyymmdd", G::encode_yyyymmdd(f));
	int index = -1;
	const auto shifted = G::shift_months(stamp, 12, index);
	emit("shift_months", std::array<long long, 2>{static_cast<long long>(shifted), index});
}

static void emitReading(const std::string &key, TS::Epoch epoch) {
	emit(key, epoch);
	emit(key + ".text", TS::to_s(epoch));
}

static void emitReading(const std::string &key, TimeStamp stamp) {
	emit(key, stamp);
	emit(key + ".text", D::to_s(stamp));
}

static void ordinalDates() {
	const auto satellite = D::parse_tle_epoch("00179.78495062");
	emit("datetime_fractional_day_of_year",
	     static_cast<double>(D::fractional_day_of_year(D::make(2024, 2, 29, 12))));
	emitReading("datetime_from_fractional_day_of_year",
	            D::from_fractional_day_of_year(2024, 60.5L));
	emitReading("datetime_parse_tle_epoch", satellite);
	emit("datetime_format_tle_epoch", D::format_tle_epoch(satellite));
	const auto precise = D::make_ns(2024, 2, 29, 12, 0, 0, 1);
	emit("datetime_fractional_day_of_year.split",
	     std::array<TimeStamp, 2>{static_cast<TimeStamp>(D::day_of_year(precise)),
	                              precise % D::DATE_PART});
	emitReading("datetime_from_fractional_day_of_year.split",
	            D::from_fractional_day_of_year(2024, D::fractional_day_of_year(precise)));
	emitReading("datetime_parse_tle_epoch.line",
	            D::parse_tle_epoch(
	                "1 00005U 58002B   00179.78495062  .00000023  00000-0  28098-4 0  4753"));
	emit("datetime_format_tle_epoch.carry",
	     D::format_tle_epoch(D::make_ns(1999, 12, 31, 23, 59, 59, 999568000)));
}

static void timeScales(bool includeGrid) {
	using enum TS::Scale;
	const auto utc = TS::parse(UTC, "2017-01-01T12:00:00Z");
	const auto leap = TS::make(UTC, 2016, 12, 31, 23, 59, 60, 123456789);
	TS::Context ctx;
	ctx.earth = TS::EarthOrientation{20170101, 0.59072865, TS::Quality::Observed, "sample"};
	const auto ut1 = TS::convert(utc, UT1, ctx);
	const auto tt = TS::convert(utc, TT);
	const auto jd = TS::julian_date(utc, TS::Origin::MJD);
	const auto week = TS::gps_week(utc);
	emit("timescale_scale_from_string", TS::scale_name(TS::scale_from_string("TDT")));
	emit("timescale_scale_name", TS::scale_name(TT));
	emitReading("timescale_make", leap);
	emitReading("timescale_parse", utc);
	emit("timescale_to_s", TS::to_s(leap));
	emitReading("timescale_convert", ut1);
	emit("timescale_elapsed", TS::elapsed(leap, utc));
	emit("timescale_tai_minus_utc", TS::tai_minus_utc(utc));
	emit("timescale_ut1_minus_utc", TS::ut1_minus_utc(utc, ctx));
	emit("timescale_tt_minus_ut1", TS::tt_minus_ut1(utc, ctx));
	emit("timescale_seconds_of_day", TS::seconds_of_day(leap));
	emit("timescale_utc_day_length", TS::utc_day_length(leap));
	emit("timescale_julian_date", jd);
	emitReading("timescale_from_julian_date", TS::from_julian_date(jd));
	emit("timescale_julian_centuries", TS::julian_centuries(tt));
	emit("timescale_seconds_since_j2000", static_cast<double>(TS::seconds_since_j2000(utc)));
	emitReading("timescale_from_seconds_since_j2000", TS::from_seconds_since_j2000(0, UTC));
	emit("timescale_gps_week", week);
	emitReading("timescale_from_gps_week", TS::from_gps_week(week));
	emit("timescale_tdb_minus_tt", TS::tdb_minus_tt(tt));
	// Additional examples exercise alternate signatures and precision boundaries.
	const auto before = TS::make(TT, 2000, 1, 1, 11, 59, 59, 999999999);
	emit("timescale_seconds_since_j2000.split", TS::elapsed(TS::make(TT, 2000, 1, 1, 12), before));
	emitReading("timescale_from_seconds_since_j2000.split", TS::from_seconds_since_j2000(-1e-9L));
	emit("timescale_julian_date.leap", TS::julian_date(leap));
	emitReading("timescale_from_julian_date.leap", TS::from_julian_date(TS::julian_date(leap)));
	emit("timescale_gps_week.rollover", TS::gps_week(TS::make(UTC, 2019, 4, 7, 0, 0, 0, 1)));
	emitReading("timescale_from_gps_week.rollover", TS::from_gps_week({2048, 18000000001LL}));
	TS::Context leapContext;
	leapContext.earth =
	    TS::EarthOrientation{20161231, -0.40871789, TS::Quality::Observed, "sample"};
	const auto previousUt1 = TS::convert(leap, UT1, leapContext);
	emit("timescale_elapsed.contexts", TS::elapsed(previousUt1, ut1, leapContext, ctx));
	emit("timescale_utc_day_length.normal", TS::utc_day_length(utc));
	emit("timescale_tai_minus_utc.leap", TS::tai_minus_utc(leap));
	emitReading("timescale_convert.atomic", TS::convert(leap, TAI));

	if (!includeGrid)
		return;
	for (const auto scale : {UTC, TAI, TT, UT1, TCG, TDB, TCB, GPS})
		emit("leap." + std::string(TS::scale_name(scale)), TS::convert(leap, scale, leapContext));
}

int main(int argc, char **argv) {
	std::cout << std::boolalpha << std::showpoint
	          << std::setprecision(std::numeric_limits<double>::max_digits10);
	try {
		if (argc == 2 && std::string_view(argv[1]) == "clock") {
			clockReadings();
			return 0;
		}
		if (argc == 2) {
			const std::string_view group(argv[1]);
			if (group != "time" && group != "all")
				throw Error("Expected time, clock or all");
			ordinalDates();
			timeScales(group == "all");
			if (group == "time")
				return 0;
		}
		defaults();
		timestamps();
		calendar_fields();
		arithmetic();
		terms();
		diagnostics();
		gregorian();
	} catch (const Error &e) {
		std::cerr << e.why() << '\n';
		return 1;
	}
}
