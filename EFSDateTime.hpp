/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSDateTime.hpp
* Date    : 12/17/2026 (10/25/2018) (2/13/1999)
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

/// @file EFSDateTime.hpp
/// @brief Packed civil timestamps, component access, parsing and arithmetic.

#pragma once

// Installed headers carry the library setting. Standalone source builds default to checks.
#if __has_include(<EFSBuildConfig.hpp>)
#include <EFSBuildConfig.hpp>
#elif !defined(EFS_ENABLE_TIMESTAMP_CHECKS)
#define EFS_ENABLE_TIMESTAMP_CHECKS 1
#endif

static_assert(EFS_ENABLE_TIMESTAMP_CHECKS == 0 || EFS_ENABLE_TIMESTAMP_CHECKS == 1,
              "EFS_ENABLE_TIMESTAMP_CHECKS must be 0 or 1");

#include <array>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>

/// Civil dates, calendars, intervals and astronomical time.
namespace EFS {

/// A zone-free civil timestamp. The upper 17 bits count days starting at one
/// on 1900-01-01. The low 47 bits hold nanoseconds since midnight. Day zero
/// is invalid. Use DateTime::days_between() for civil intervals.
using TimeStamp = unsigned long long;
static_assert(sizeof(TimeStamp) == 8, "EFS timestamps require a 64-bit unsigned long long");

/// Weekday numbers from Sunday (1) through Saturday (7).
enum Day {
	SUNDAY = 1,
	MONDAY = 2,
	TUESDAY = 3,
	WEDNESDAY = 4,
	THURSDAY = 5,
	FRIDAY = 6,
	SATURDAY = 7
};

/// Month numbers from January (1) through December (12).
enum Month {
	JANUARY = 1,
	FEBRUARY = 2,
	MARCH = 3,
	APRIL = 4,
	MAY = 5,
	JUNE = 6,
	JULY = 7,
	AUGUST = 8,
	SEPTEMBER = 9,
	OCTOBER = 10,
	NOVEMBER = 11,
	DECEMBER = 12
};

/// Output styles for DateTime::to_s().
enum Format {
	FORMAT_SUMMIT,       ///< Compact year, month and day, e.g. 20240229.
	FORMAT_MATLAB,       ///< Day and abbreviated month, e.g. 29-Feb-2024.
	FORMAT_MATLAB_TEFSE, ///< Day and abbreviated month without separators, e.g. 29Feb2024.
	FORMAT_FULL,         ///< Month first, e.g. 02/29/2024.
	FORMAT_EUROPEAN,     ///< Day first, e.g. 29/02/2024.
	FORMAT_FINNISH,      ///< Day first with dots, e.g. 29.02.2024.
	FORMAT_DATETIME      ///< Date and time to at least milliseconds, e.g. 20240229T12:30:00.123.
};

/// Civil date and time operations for 1900-01-01 through 2258-11-10.
/// Months and days start at one. Time fields start at zero. EFSDateTimeCalc.hpp extends this
/// namespace with civil intervals and calendar arithmetic.
namespace DateTime {

/// Date-only formats for to_string(). Use DateTime::to_s() to include the time.
enum DateFormat : int {
	Format_Summit,       ///< Compact date, e.g. 20240229.
	Format_Matlab,       ///< Abbreviated month, e.g. 29-Feb-2024.
	Format_Matlab_Terse, ///< Abbreviated month without separators, e.g. 29Feb2024.
	Format_Full,         ///< Month first, e.g. 02/29/2024.
	Format_European,     ///< Day first, e.g. 29/02/2024.
	Format_Finnish,      ///< Day first with dots, e.g. 29.02.2024.
};

/// @name Representation and limits
/// @{

/// Build-time policy for already packed timestamp inputs. Explicit validators always check.
inline constexpr bool timestamp_checks_enabled = EFS_ENABLE_TIMESTAMP_CHECKS;

/// Distance between packed timestamps at the same time on consecutive days.
/// DATE_PART - 1 masks the time field. Only values through MAX_NANOSECOND are valid.
inline constexpr TimeStamp DATE_PART = TimeStamp{1} << 47;

/// First millisecond of a day.
inline constexpr int MIN_MILLISECOND = 0;

/// Last valid millisecond of a day, 86,399,999.
inline constexpr int MAX_MILLISECOND = 24 * 3600 * 1000 - 1;

/// Nanoseconds per millisecond.
inline constexpr TimeStamp NS_PER_MS = 1'000'000;

/// Last valid nanosecond of a day.
inline constexpr TimeStamp MAX_NANOSECOND = 86'400 * 1'000'000'000ULL - 1;
static_assert(MAX_NANOSECOND < DATE_PART);

/// First supported Gregorian year.
inline constexpr int MIN_YEAR = 1900;

/// Last year supported by the timestamp interface.
inline constexpr int MAX_YEAR = 2258;

/// First one-based day number.
inline constexpr int MIN_DATE = 1;

/// Last one-based day number.
inline constexpr int MAX_DATE = 131'071;
static_assert(std::numeric_limits<TimeStamp>::max() / DATE_PART == MAX_DATE,
              "Timestamp validation assumes every nonzero day fits the calendar");

/// Midnight on 1900-01-01.
inline constexpr TimeStamp MIN_DATETIME = MIN_DATE * DATE_PART;

/// Last nanosecond of 2258-11-10.
inline constexpr TimeStamp MAX_DATETIME = MAX_DATE * DATE_PART + MAX_NANOSECOND;

/// Sentinel for failed construction with checking disabled.
inline constexpr TimeStamp INVALID_DATETIME = 0;

/// Clear the time fields without checking the input.
TimeStamp start_of_day(TimeStamp timestamp) noexcept;

/// Return the signed difference in civil day numbers, ignoring both times of day.
/// Extract both days before subtracting so even a 1 ns midnight crossing counts.
constexpr std::int64_t days_between(TimeStamp start, TimeStamp end) noexcept {
	return static_cast<std::int64_t>(end / DATE_PART) -
	       static_cast<std::int64_t>(start / DATE_PART);
}

/// @}

/// Internal Gregorian conversion tables and arithmetic. Callers must validate inputs before using
/// unchecked functions.
namespace Gregorian {

/// First year covered by the built-in holiday rules.
inline constexpr int firstCalendarYear = 1900;
/// Final year in the holiday tables.
inline constexpr int lastCalendarYear = 2099;

/// One-based ordinal of Easter Monday for each supported year.
extern const std::array<std::uint8_t, lastCalendarYear - firstCalendarYear + 1> easter_mondays;

/// Apply the Gregorian leap-year rule without a lookup table.
constexpr bool leap(int year) noexcept {
	return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

/// The day field cannot exceed MAX_DATE. Reject day zero and unused clock values.
constexpr bool valid_timestamp(TimeStamp timestamp) noexcept {
	return timestamp >= MIN_DATETIME && timestamp % DATE_PART <= MAX_NANOSECOND;
}

/// Throw Error for a timestamp outside the civil range or with invalid time fields.
void require_valid(TimeStamp timestamp);

/// Always protect Gregorian table indices, even when the caller guarantees a valid clock.
constexpr bool safe_to_decode(TimeStamp timestamp) noexcept {
	if constexpr (timestamp_checks_enabled)
		return valid_timestamp(timestamp);
	return timestamp - MIN_DATETIME <= MAX_DATETIME - MIN_DATETIME;
}

/// Reject unsafe table indices before decoding a packed day.
inline void require_decodable(TimeStamp timestamp) {
	if (!safe_to_decode(timestamp)) [[unlikely]]
		require_valid(timestamp);
}

/// Count complete days from 1900-01-01 to the start of the requested year.
constexpr int days_before_year(int year) noexcept {
	// There were 461 leap years in years 0 through 1899, including year zero.
	return 365 * (year - MIN_YEAR) - 461 + (year + 3) / 4 - (year + 99) / 100 + (year + 399) / 400;
}

/// Packed midnight for January 1 of each year, with MAX_DATETIME as the final sentinel.
extern const std::array<TimeStamp, MAX_YEAR + 2> year_starts;

/// Count days before the selected month in a common or leap year.
int month_start(int month, bool is_leap) noexcept;

/// Subtract consecutive month offsets to obtain the day count.
int month_length(int month, bool is_leap) noexcept;

/// Convert a zero-based day of year to month times 32 plus day. Row one covers leap years.
extern const std::array<std::array<std::uint16_t, 366>, 2> month_days;

/// Construct midnight directly. The caller must provide a valid year, month and day.
TimeStamp midnight(int year, int month, int day) noexcept;

/// Return midnight or INVALID_DATETIME for invalid Gregorian fields.
TimeStamp try_midnight(int year, int month, int day) noexcept;

/// Estimate the year of a valid timestamp using the 400-year average and correct at the boundary.
int year_unchecked(TimeStamp timestamp) noexcept;

/// Decoded Gregorian components of a civil date.
struct CalendarFields {
	int year;    ///< Full year.
	int month;   ///< Month starting at one.
	int day;     ///< Day of month starting at one.
	int ordinal; ///< Day of year starting at one.
};

/// Decode a valid timestamp using the year starts and the ordinal-to-month lookup.
CalendarFields decode_unchecked(TimeStamp timestamp) noexcept;

/// Compose a decimal YYYYMMDD integer from decoded fields.
int encode_yyyymmdd(const CalendarFields &fields) noexcept;

/// Convert a valid day number to the Sunday-based weekday number.
constexpr int weekday_unchecked(TimeStamp timestamp) noexcept {
	return static_cast<int>((timestamp / DATE_PART) % 7) + 1;
}

/// Shift whole days while preserving time. Return INVALID_DATETIME on failure.
TimeStamp shift_days(TimeStamp timestamp, std::int64_t days) noexcept;

/// Shift whole months with day clamping. Return INVALID_DATETIME on failure.
/// On success write the zero-based month index since January of year zero.
TimeStamp shift_months(TimeStamp timestamp, int months, int &monthIndex) noexcept;

} // namespace Gregorian

/// @name Construction and conversion
/// @{

/// Build a timestamp from civil fields with optional time down to milliseconds.
/// Months use 1 to 12, hours 0 to 23, minutes and seconds 0 to 59 and milliseconds 0 to 999. With
/// check set to false, invalid fields return INVALID_DATETIME.
/// @throws Error for invalid fields when checking is enabled.
TimeStamp make(const int year, const int month, const int day, const int hour = 0,
               const int minute = 0, const int second = 0, const int millisecond = 0,
               const bool check = true);

/// Construct a timestamp with a fraction of 0 to 999,999,999 nanoseconds.
/// @throws Error for invalid date or time fields.
TimeStamp make_ns(int year, int month, int day, int hour, int minute, int second, int nanosecond);

/// Read text with parse().
TimeStamp make(const std::string &date);

/// Parse a date or a timestamp. See parse().
TimeStamp date(const std::string &date);

/// Construct midnight from Gregorian fields. With check disabled, invalid fields return zero.
TimeStamp date(const int year, const int month, const int day, const bool check = true);

/// Convert an integer YYYYMMDD to midnight.
TimeStamp date(const int d, const bool check = true);

/// Convert YYYYMMDD to midnight. Invalid input throws Error unless check is false, in which
/// case the result is zero.
TimeStamp from_yyyymmdd(const int date, const bool check = true);

/// Return the decimal year, month and day as YYYYMMDD, ignoring the time.
int to_yyyymmdd(TimeStamp date);

/// Convert a decimal YYYYMMDD value to midnight. Disable checking to return INVALID_DATETIME on
/// failure.
TimeStamp from_YYYYMMDD(const int date, const bool check = true);

/// Pack the date into a decimal YYYYMMDD integer, dropping the time fields.
int to_YYYYMMDD(TimeStamp date);

/// Write the calendar year, month and day to the output references.
void get_ymd(TimeStamp date, int &year, int &month, int &day);

/// Construct midnight from civil fields. Set check to false to obtain zero for invalid input.
TimeStamp set_ymd(const int year, const int month, const int day, const bool check = true);

/// Read the current local date at midnight.
TimeStamp today();

/// @}

/// @name Date and time components
/// @{

/// Extract the one-based day number without validation. Pass a TimeStamp here.
/// The int overload interprets its argument as YYYYMMDD and constructs a timestamp.
unsigned long int date(TimeStamp datetime);

/// Extract whole milliseconds since midnight without validation.
unsigned long int time(TimeStamp datetime);

/// Read the full Gregorian year.
int year(TimeStamp date);

/// Read the one-based month.
int month(TimeStamp date);

/// Read the one-based day of the month.
int day(TimeStamp date);

/// Read the hour on a 24-hour clock.
int hour(TimeStamp datetime);

/// Read the minute within the hour.
int minute(TimeStamp datetime);

/// Read the second within the minute.
int second(TimeStamp datetime);

/// Read whole milliseconds within the second (0 to 999).
int millisecond(TimeStamp datetime);

/// Read whole microseconds within the second (0 to 999,999).
int microsecond(TimeStamp datetime);

/// Read nanoseconds within the second (0 to 999,999,999).
int nanosecond(TimeStamp datetime);

/// Return a weekday number from SUNDAY to SATURDAY for a valid date.
constexpr int weekday(const TimeStamp datetime) {
	// Preserve the legacy weekday value for the invalid date sentinel.
	return datetime < MIN_DATETIME ? MONDAY : Gregorian::weekday_unchecked(datetime);
}

/// Return the ordinal day, starting with 1 on January 1.
int day_of_year(TimeStamp date);

/// One-based civil ordinal with the fraction of a uniform 86400-second day.
/// January 1 at noon is 1.5. Keep long double precision for nanoseconds.
long double fractional_day_of_year(TimeStamp datetime);

/// Convert a one-based fractional ordinal to a timestamp, rounding to the
/// nearest nanosecond. The integer day must belong to the specified year.
TimeStamp from_fractional_day_of_year(int year, long double ordinal);

/// Apply the Gregorian four-year, century and 400-year rules.
constexpr bool is_leap_year(const int year) { return Gregorian::leap(year); }

/// Return the length of a month given the leap-year status.
/// @pre The month is in the range 1 to 12.
unsigned long int month_length(const int month, const bool leapYear);

/// Count days from January 1 to the beginning of a month.
/// @pre The month is in the range 1 to 12.
unsigned long int month_offset(const int month, const bool leapYear);

/// Count days before January 1 of the supplied year, relative to 1900-01-01.
/// @pre The year is in the range MIN_YEAR through MAX_YEAR.
unsigned long int year_offset(const int year);

/// Read the system clock in local civil time at the available clock resolution.
TimeStamp now();

/// @}

/// @name Validation and text formats
/// @{

/// Check both the supported date range and the nanosecond field.
bool is_valid_date(TimeStamp date);

/// Check whether the fields form a supported Gregorian date.
bool is_valid_date(const int year, const int month, const int day);

/// Reduce years 1951 through 2050 to their final two digits. Leave other years unchanged.
int little_year(const int y);

/// Expand 00 through 50 into 2000 through 2050 and 51 through 99 into 1951 through 1999.
int big_year(const int y);

/// Read a timestamp such as 20240229T12:30:00.123 or a date such as 29-Feb-2024.
/// Timestamp fractions have three, six or nine decimal digits.
/// Accept YYYYMMDD, YYYY-MM-DD, named months and numeric dates with slashes or dots.
/// Ambiguous slash-separated dates use month first. A missing time means midnight.
/// @throws Error if the input cannot be parsed into a valid date.
TimeStamp parse(const std::string &input);

/// Read a TLE epoch field YYDDD.dddddddd or columns 19 to 32 of a 69-character
/// first line. Only the epoch is parsed. Returns a UTC calendar label with
/// nominal 86400-second days and years in 1957 through 2056.
TimeStamp parse_tle_epoch(std::string_view text);

/// Format a UTC calendar label as YYDDD.dddddddd, rounding to the nearest
/// 864 microseconds. Halfway values round forward. Year overflow raises Error.
std::string format_tle_epoch(TimeStamp datetime);

/// Parse a date or timestamp with parse().
TimeStamp from_string(const std::string &date);

/// Format just the date, defaulting to YYYYMMDD. Invalid timestamps produce InvalidDay.
std::string to_string(TimeStamp date, const DateFormat format = Format_Summit);

/// Format midnight as YYYYMMDD and other times with FORMAT_DATETIME.
std::string to_s(TimeStamp date);

/// Format with the requested style. Invalid timestamps produce the string InvalidDay.
std::string to_s(TimeStamp date, const Format format);

/// Extract the year, month and day into the output references.
void get(TimeStamp date, int &year, int &month, int &day);

/// Extract all date and time fields, including the millisecond.
void get(TimeStamp date, int &year, int &month, int &day, int &hour, int &minute, int &second,
         int &millisecond);

/// Extract all seven fields, with the last in nanoseconds within the second.
void get_ns(TimeStamp datetime, int &year, int &month, int &day, int &hour, int &minute,
            int &second, int &nanosecond);

/// @}

/// @name Month and weekday queries
/// @{

/// Return the day within the month.
int day_of_month(TimeStamp date);

/// Return the one-based ordinal of a civil date.
int day_of_year(const int year, const int month, const int day);

/// Return the number of days in the specified year and month.
int days_in_month(const int year, const int month);

/// Return the length of the month containing the timestamp.
int days_in_month(TimeStamp date);

/// Move to the last day of the month, preserving time.
TimeStamp last_date_in_month(TimeStamp date);

/// Move to the first day of the month, preserving time.
TimeStamp first_date_in_month(TimeStamp date);

/// Check whether the day exists in this month and year.
bool is_day_in_month(const int year, const int month, const int day);

/// Return the weekday number. Checked builds reject invalid timestamps.
inline int week_day(TimeStamp date) {
	if (timestamp_checks_enabled && !Gregorian::valid_timestamp(date)) [[unlikely]]
		Gregorian::require_valid(date);
	// The high three bits of (n / 7 mod 1) encode the remainder because
	// floor(8 * r / 7) == r for r in [0, 6]. The rounded reciprocal adds
	// 3n / (7 * 2^32), below the smallest margin of 1/56 in this range.
	constexpr std::uint64_t scale = std::uint64_t{1} << 32;
	constexpr std::uint32_t reciprocal = (scale + 6) / 7;
	static_assert(MAX_DATE * 24ULL < scale);
	const auto n = static_cast<std::uint32_t>(date / DATE_PART);
	const std::uint32_t fraction = n * reciprocal;
	return static_cast<int>(fraction >> 29) + 1;
}

/// Test for Saturday or Sunday.
inline bool is_weekend(TimeStamp date) {
	const int weekday = week_day(date);
	return weekday == SUNDAY || weekday == SATURDAY;
}

/// Test for Monday through Friday, regardless of holidays.
bool is_week_day(TimeStamp date);

/// Match the first three letters of an English weekday, returning zero for unknown input.
int day_of_week(const std::string &day);

/// Return the three-letter English name, or NaD for an invalid number.
std::string day_of_week_short_name(int day);

/// Return the full English weekday name.
std::string day_of_week_name(int day);

/// Return the uppercase English name, or Unknown for an invalid number.
std::string day_of_weekName(int day);

/// Find the third Wednesday of the month, preserving time.
TimeStamp third_wednesday_of_month(TimeStamp date);

/// Return the ordinal day of Easter Monday for years 1900 through 2099.
int easter_monday(const int year);

/// @}

/// @name Arithmetic
/// @{

/// Add signed nanoseconds, carrying across midnight.
TimeStamp add_nanoseconds(TimeStamp datetime, std::int64_t nanoseconds);

/// Add signed microseconds, preserving any sub-microsecond remainder.
TimeStamp add_microseconds(TimeStamp datetime, std::int64_t microseconds);

/// Add a signed number of milliseconds, carrying across midnight.
TimeStamp add_milliseconds(TimeStamp datetime, const int milliseconds);

/// Add seconds while retaining fractional seconds.
TimeStamp add_seconds(TimeStamp datetime, const int seconds);

/// Shift by a signed number of minutes.
TimeStamp add_minutes(TimeStamp datetime, const int minutes);

/// Shift by a signed number of hours, treating each day as 24 hours.
TimeStamp add_hours(TimeStamp datetime, const int hours);

/// Add calendar days, preserving the time of day.
TimeStamp add_days(TimeStamp date, const int days);

/// Shift by weeks and optionally select a weekday from SUNDAY through SATURDAY. Zero keeps
/// the original weekday. With nearest enabled, the result may be in an adjacent week.
TimeStamp add_weeks(TimeStamp date, const int weeks, const int targetDay = 0,
                    const bool nearest = false);

/// Shift by months, clamping the day to the length of the destination month.
/// With targetDay zero, keep the original day where possible. Values 1 through 31 select a
/// specific day. With nearest enabled, also consider the adjacent months. Time of day is
/// retained.
TimeStamp add_months(TimeStamp date, const int months, const int targetDay = 0,
                     const bool nearest = false);

/// Shift by years using the day-target and clamping rules of add_months().
TimeStamp add_years(TimeStamp date, const int years, const int targetDay = 0,
                    const bool nearest = false);

/// Check whether the month and day specify the last day of February.
bool is_end_of_february(const int year, const int month, const int day);

/// Count days in a forward interval excluding February 29 in the start-exclusive,
/// end-inclusive range.
int non_leap_days(TimeStamp start, TimeStamp end);

/// @}

} // namespace DateTime

} // namespace EFS
