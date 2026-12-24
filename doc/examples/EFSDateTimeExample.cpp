/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSDateTimeExample.cpp
* Date    : 12/22/2026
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

/// @file EFSDateTimeExample.cpp
/// Construct timestamps, read civil fields, shift clocks and convert TLE epochs.
#include "../EFSExampleChecks.hpp"
#include <EFSDateTime.hpp>
#include <array>
#include <iterator>
#include <sstream>

static void construction() {
	std::cout << "\nConstructing and formatting timestamps\n";

	// Build a leap-day trade time from Gregorian fields and a 24-hour clock.
	const TimeStamp trade = DT::make(2024, 2, 29, 12, 30, 45, 123); // 6382490142037124800
	// Parse the same time from the fixed-width timestamp representation.
	const TimeStamp parsed = DT::parse("20240229T12:30:45.123"); // 6382490142037124800
	// Format the trade with all time fields, including three millisecond digits.
	const auto full = DT::to_s(trade, EFS::FORMAT_DATETIME); // "20240229T12:30:45.123"
	// Read the formatted text back into a packed timestamp.
	const auto restored = DT::from_string(full); // 6382490142037124800
	// Format only the date using an abbreviated English month.
	const auto named = DT::to_string(trade, DT::Format_Matlab); // "29-Feb-2024"
	// Use the text overload of make to read the named date at midnight.
	const auto midnight = DT::make(named); // 20240229
	// Clear the time fields without changing the civil day.
	const auto start = DT::start_of_day(trade); // 20240229
	check(trade == 6382490142037124800ULL && full == "20240229T12:30:45.123" &&
	          named == "29-Feb-2024",
	      "expected timestamp and formats");
	check(trade == parsed && restored == trade && midnight == start, "timestamp round trip");
	std::cout << "  Trade = " << full << "\n  Date only = " << named << '\n';

	// Construct midnight from a year, a month number and a day number.
	const auto civil = DT::date(2024, EFS::FEBRUARY, 29); // 20240229
	// Read a year-first date with separators using the text overload.
	const auto separated = DT::date("2024-02-29"); // 20240229
	// An int argument to date represents the decimal digits YYYYMMDD.
	const auto compact = DT::date(20240229); // 20240229
	// A TimeStamp argument to date extracts the one-based civil day number.
	const auto dayNumber = DT::date(trade); // 45350
	// Extract the number of elapsed milliseconds since midnight.
	const auto elapsed = DT::time(trade); // 45045123 ms
	check(civil == start && separated == start && compact == start, "date overloads");
	check(dayNumber == 45350 && elapsed == 45045123 &&
	          ((TimeStamp{dayNumber} << 47) | (elapsed * DT::NS_PER_MS)) == trade,
	      "packed date and time fields");
	std::cout << "  Packed value = " << trade << " (day " << dayNumber << ", " << elapsed
	          << " ms)\n";

	// Pack an integer date from a data feed, validating its month and day.
	const auto feed = DT::from_yyyymmdd(20240229); // 20240229
	// Export the trade date as an integer, discarding the time.
	const int digits = DT::to_yyyymmdd(trade); // 20240229
	// The uppercase spelling also constructs midnight from YYYYMMDD.
	const auto imported = DT::from_YYYYMMDD(digits); // 20240229
	// Export with the matching uppercase spelling.
	const int exported = DT::to_YYYYMMDD(imported); // 20240229
	check(feed == start && imported == feed && exported == 20240229, "integer date conversion");

	// Read the local date at midnight.
	const auto today = DT::today(); // local midnight
	// Read the current local time at system clock resolution.
	const auto now = DT::now(); // local clock time
	// Calendar dates vary by run. Check validity and midnight without assuming a time zone.
	check(DT::is_valid_date(today) && DT::time(today) == 0 && DT::is_valid_date(now),
	      "local clock");
	// Format both clock readings using the default timestamp representation.
	std::cout << "  Today = " << DT::to_s(today) << " (local midnight)\n"
	          << "  Now = " << DT::to_s(now) << " (local clock)\n";
}

static void tleEpoch() {
	// Decode the 14-character epoch field of the Vanguard 1 verification TLE.
	const auto satellite = DT::parse_tle_epoch("00179.78495062"); // 2000-06-27T18:50:19.733568
	// Read the one-based fractional day of year on the TLE's 86400-second day.
	const auto ordinal = DT::fractional_day_of_year(satellite); // 179.78495062
	// Recover the original UTC calendar label to the nanosecond.
	const auto restored =
	    DT::from_fractional_day_of_year(2000, ordinal); // 2000-06-27T18:50:19.733568
	// Format a UTC calendar label for columns 19 through 32 of the first TLE line.
	const auto field = DT::format_tle_epoch(restored); // 00179.78495062
	check(std::abs(ordinal - 179.78495062L) < 1e-15L && restored == satellite &&
	          field == "00179.78495062",
	      "TLE epoch and ordinal");
}
static void components() {
	std::cout << "\nCivil and clock fields\n";

	// Parse a time near midnight so the clock components are easy to distinguish.
	const auto stamp = DT::parse("20240229T23:58:07.006007008"); // 20240229T23:58:07.006007008
	// Read the four-digit calendar year.
	const int year = DT::year(stamp); // 2024
	// Read the month, with January numbered one.
	const int month = DT::month(stamp); // 2
	// Read the day within the month.
	const int day = DT::day(stamp); // 29
	// Read the hour on a 24-hour clock.
	const int hour = DT::hour(stamp); // 23
	// Read the minutes within the current hour.
	const int minute = DT::minute(stamp); // 58
	// Read the seconds within the current minute.
	const int second = DT::second(stamp); // 7
	// Read just the fractional part of the second in milliseconds.
	const int ms = DT::millisecond(stamp); // 6
	check(year == 2024 && month == 2 && day == 29 && hour == 23 && minute == 58 && second == 7 &&
	          ms == 6,
	      "individual fields");

	// Read the same fraction in whole microseconds.
	const int us = DT::microsecond(stamp); // 6007
	// Read all nine fractional digits as an integer.
	const int ns = DT::nanosecond(stamp); // 6007008
	int y, m, d, h, min, sec, millis, nanos;
	// Extract all seven fields without losing sub-millisecond precision.
	DT::get_ns(stamp, y, m, d, h, min, sec, nanos); // 2024, 2, 29, 23, 58, 7, 6007008
	// Rebuild the original timestamp from those fields.
	const auto exact = DT::make_ns(y, m, d, h, min, sec, nanos);
	// Advance one microsecond while retaining the final eight nanoseconds.
	const auto later = DT::add_microseconds(exact, 1); // 20240229T23:58:07.006008008
	// Subtract the same duration in nanoseconds.
	const auto back = DT::add_nanoseconds(later, -1000);
	check(us == 6007 && ns == 6007008 && nanos == ns && exact == stamp && back == stamp,
	      "nanosecond round trip");

	// Decode all seven fields in one call using output references.
	DT::get(stamp, y, m, d, h, min, sec, millis); // 2024, 2, 29, 23, 58, 7, 6
	check(y == year && m == month && d == day && h == hour && min == minute && sec == second &&
	          millis == ms,
	      "full field extraction");
	// Decode the three civil fields when no time fields are needed.
	DT::get(stamp, y, m, d); // 2024, 2, 29
	// Rebuild midnight from the extracted year, month and day.
	const auto midnight = DT::set_ymd(y, m, d); // 20240229
	// Extract just the civil fields using the matching get_ymd spelling.
	DT::get_ymd(midnight, y, m, d); // 2024, 2, 29
	// Check a complete packed timestamp, including its time field.
	const bool valid = DT::is_valid_date(stamp); // true
	// Check a proposed date before constructing it. February 2023 had 28 days.
	const bool invalidLeapDay = DT::is_valid_date(2023, 2, 29); // false
	// Disable throwing to receive INVALID_DATETIME on an impossible date.
	const auto rejected = DT::set_ymd(2023, 2, 29, false); // 0 (INVALID_DATETIME)
	check(valid && !invalidLeapDay && rejected == DT::INVALID_DATETIME, "validation");

	// Abbreviate 2024 to the two-digit year 24.
	const int shortYear = DT::little_year(y); // 24
	// Expand 24 using the library's two-digit year window.
	const int expanded = DT::big_year(shortYear); // 2024
	check(shortYear == 24 && expanded == year && m == month && d == day, "year and date fields");
	std::cout << "  Year " << y << ", month " << m << ", day " << d << ", " << h << " h " << min
	          << " min " << sec << " s " << millis << " ms\n";
}

static void monthsAndWeekdays() {
	std::cout << "\nLeap years, months and weekdays\n";

	// Choose the final day of February in a leap year.
	const auto leapDay = DT::date(20240229); // 20240229
	// Test the Gregorian leap-year rule.
	const bool leap = DT::is_leap_year(2024); // true
	// Get February's length when the leap-year flag is already known.
	const auto length = DT::month_length(EFS::FEBRUARY, leap); // 29
	// Count days from January 1 up to the beginning of February.
	const auto monthOffset = DT::month_offset(EFS::FEBRUARY, leap); // 31
	// Count whole days before the start of 2024 since 1900-01-01.
	const auto yearOffset = DT::year_offset(2024); // 45290
	// Get the one-based day within February.
	const int inMonth = DT::day_of_month(leapDay); // 29
	// Get the one-based day within 2024 from the timestamp.
	const int ordinal = DT::day_of_year(leapDay); // 60
	// Calculate the same ordinal directly from civil fields.
	const int fromFields = DT::day_of_year(2024, 2, 29); // 60
	// Find the length of February using a year and month.
	const int fromMonth = DT::days_in_month(2024, 2); // 29
	// Find the length of the month that contains a timestamp.
	const int fromStamp = DT::days_in_month(leapDay); // 29
	// Test whether a requested day exists in this particular month.
	const bool exists = DT::is_day_in_month(2024, 2, 29); // true
	// Recognize the last day of February in this year.
	const bool febEnd = DT::is_end_of_february(2024, 2, 29); // true
	check(leap && exists && febEnd && length == 29 && fromMonth == 29 && fromStamp == 29,
	      "February length");
	check(yearOffset == 45290 && monthOffset == 31 && inMonth == 29 && ordinal == 60 &&
	          fromFields == ordinal && (yearOffset + ordinal) * DT::DATE_PART == leapDay,
	      "day numbering");

	// Move to the first day of the same month, keeping the time of day.
	const auto first = DT::first_date_in_month(leapDay); // 20240201
	// Move from February 1 to the month end.
	const auto last = DT::last_date_in_month(first); // 20240229
	// Locate the third Wednesday within that month.
	const auto wednesday = DT::third_wednesday_of_month(first); // 20240221
	// Look up Easter Monday as a day-of-year number for 2024.
	const int easter = DT::easter_monday(2024); // 92
	check(last == leapDay && easter == 92, "month end and Easter Monday");
	printDate("Third Wednesday", wednesday, "20240221");

	// Read the Sunday-based weekday number of a known valid date.
	const int weekday = DT::weekday(leapDay); // 5
	// Validate the timestamp before returning its weekday number.
	const int checked = DT::week_day(leapDay); // 5
	// Convert a weekday name to the corresponding EFS day number.
	const int thursday = DT::day_of_week("Thursday"); // 5
	// Get the three-letter English abbreviation.
	const auto abbreviation = DT::day_of_week_short_name(weekday); // "Thu"
	// Get the full weekday name in title case.
	const auto name = DT::day_of_week_name(weekday); // "Thursday"
	// The mixed-case function name returns the uppercase weekday name.
	const auto uppercase = DT::day_of_weekName(weekday); // "THURSDAY"
	// Check for Saturday or Sunday.
	const bool weekend = DT::is_weekend(leapDay); // false
	// Test for Monday through Friday using the complementary predicate.
	const bool workingWeek = DT::is_week_day(leapDay); // true
	check(abbreviation == "Thu" && name == "Thursday" && uppercase == "THURSDAY", "weekday names");
	check(weekday == thursday && checked == EFS::THURSDAY && !weekend && workingWeek,
	      "weekday calculation");
	std::cout << "  Day " << ordinal << " = " << abbreviation << ", " << name << ", " << uppercase
	          << '\n';
}

static void elapsedAndCivilTime() {
	std::cout << "\nElapsed time and calendar shifts\n";

	// Start one millisecond before the end of February.
	const auto late = DT::make(2024, 2, 29, 23, 59, 59, 999); // 20240229T23:59:59.999
	// Carry the last millisecond into March 1.
	const auto march = DT::add_milliseconds(late, 1); // 20240301
	// Subtract one second to return to February 29 at 23:59:59.
	const auto previousSecond = DT::add_seconds(march, -1); // 20240229T23:59:59.000
	// Move thirty minutes forward from midnight.
	const auto halfPast = DT::add_minutes(march, 30); // 20240301T00:30:00.000
	// Add twelve hours to reach lunchtime.
	const auto lunch = DT::add_hours(halfPast, 12); // 20240301T12:30:00.000
	// Count civil midnight boundaries, even though the interval is only one millisecond.
	const auto crossed = DT::days_between(late, march); // 1
	// Check the result against the final whole second of the previous day.
	const auto expected = DT::make(2024, 2, 29, 23, 59, 59); // 20240229T23:59:59.000
	check(crossed == 1 && previousSecond == expected, "midnight crossing");
	printDate("One second before March", previousSecond, "20240229T23:59:59.000");
	printDate("Lunch", lunch, "20240301T12:30:00.000");
}
// These helpers are implementation details. Application code should use the public API above.
static void conversionInternals() {
	namespace Gregorian = EFS::DateTime::Gregorian;
	std::cout << "\nInternal Gregorian conversions\n";

	// Check the leap-year flag used to select the February lookup table.
	const bool leap = Gregorian::leap(2024); // true
	// Count days in all complete years preceding 2024.
	const int beforeYear = Gregorian::days_before_year(2024); // 45290
	// Find the zero-based day offset of February 1.
	const int beforeMonth = Gregorian::month_start(2, leap); // 31
	// Read the length of February for that leap-year flag.
	const int length = Gregorian::month_length(2, leap); // 29
	// Validate all fields and return midnight, or the invalid sentinel on failure.
	const auto stamp = Gregorian::try_midnight(2024, 2, length); // 20240229
	// Test the packed representation without throwing.
	const bool valid = Gregorian::valid_timestamp(stamp); // true
	check(valid && beforeYear == 45290 && beforeMonth == 31 && length == 29,
	      "validated internal date");
	// Throw on an invalid input before calling the unchecked routines below.
	Gregorian::require_valid(stamp); // no exception
	// Construct midnight directly now that all three fields are known to be valid.
	const auto midnight = Gregorian::midnight(2024, 2, length); // 20240229
	// Look up just the year of a validated timestamp.
	const int year = Gregorian::year_unchecked(stamp); // 2024
	// Decode the year, month, day and ordinal in a single operation.
	const auto fields = Gregorian::decode_unchecked(stamp); // 2024, 2, 29, ordinal 60
	// Repack those fields as an eight-digit decimal date.
	const int digits = Gregorian::encode_yyyymmdd(fields); // 20240229
	// Compute the weekday without repeating the input checks.
	const int weekday = Gregorian::weekday_unchecked(stamp); // 5
	check(stamp == midnight && year == 2024 && digits == 20240229 && weekday == EFS::THURSDAY &&
	          beforeMonth + length == fields.ordinal &&
	          (beforeYear + fields.ordinal) * DT::DATE_PART == stamp,
	      "unchecked conversion");

	int index = 0;
	// Shift twelve months, clamping leap day and returning the destination month index.
	const auto anniversary = Gregorian::shift_months(stamp, 12, index); // 20250228, index 24301
	// Reach the same date by adding 365 days with range checking.
	const auto byDay = Gregorian::shift_days(stamp, 365); // 20250228
	check(index == 2025 * 12 + 1 && anniversary == byDay, "internal month index");
	printDate("Clamped leap-day anniversary", anniversary, "20250228");
}

int main() {
	construction();
	components();
	monthsAndWeekdays();
	elapsedAndCivilTime();
	conversionInternals();
}
