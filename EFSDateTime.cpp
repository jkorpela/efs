/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSDateTime.cpp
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

/// @file EFSDateTime.cpp
/// @brief Packed timestamps, precomputed Gregorian tables and elapsed-time arithmetic.

#include <EFSDateTime.hpp>

#include "EFSDateParsing.hpp"
#include <EFSError.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstring>
#include <ctime>
#include <string_view>
#include <tuple>

namespace EFS::DateTime {

// Preserve callable symbols for programs built before these functions became inline.
[[gnu::used]] static constexpr auto exportedFunctions = std::tuple{&days_between,
                                                                   &weekday,
                                                                   &week_day,
                                                                   &is_weekend,
                                                                   &is_leap_year,
                                                                   &Gregorian::leap,
                                                                   &Gregorian::valid_timestamp,
                                                                   &Gregorian::days_before_year,
                                                                   &Gregorian::weekday_unchecked};

TimeStamp start_of_day(TimeStamp timestamp) noexcept { return timestamp - timestamp % DATE_PART; }

namespace Gregorian {

/// Common-year month starts and a final entry for the year's length.
static constexpr std::array<int, 13> month_offsets{0,   31,  59,  90,  120, 151, 181,
                                                   212, 243, 273, 304, 334, 365};

/// Apply the leap-day offset to month starts after February.
static constexpr int month_start_value(int month, bool is_leap) noexcept {
	return month_offsets[month - 1] + (is_leap && month > 2);
}

/// Compute a month's length from adjacent offsets.
static constexpr int month_length_value(int month, bool is_leap) noexcept {
	return month_start_value(month + 1, is_leap) - month_start_value(month, is_leap);
}

/// One-based ordinal of Easter Monday, indexed by year minus 1900.
constexpr std::array<std::uint8_t, lastCalendarYear - firstCalendarYear + 1> easter_mondays = {
    106, 98,  90,  103, 95,  114, 106, 91,  111, 102, // 1900-1909
    87,  107, 99,  83,  103, 95,  115, 99,  91,  111, // 1910-1919
    96,  87,  107, 92,  112, 103, 95,  108, 100, 91,  // 1920-1929
    111, 96,  88,  107, 92,  112, 104, 88,  108, 100, // 1930-1939
    85,  104, 96,  116, 101, 92,  112, 97,  89,  108, // 1940-1949
    100, 85,  105, 96,  109, 101, 93,  112, 97,  89,  // 1950-1959
    109, 93,  113, 105, 90,  109, 101, 86,  106, 97,  // 1960-1969
    89,  102, 94,  113, 105, 90,  110, 101, 86,  106, // 1970-1979
    98,  110, 102, 94,  114, 98,  90,  110, 95,  86,  // 1980-1989
    106, 91,  111, 102, 94,  107, 99,  90,  103, 95,  // 1990-1999
    115, 106, 91,  111, 103, 87,  107, 99,  84,  103, // 2000-2009
    95,  115, 100, 91,  111, 96,  88,  107, 92,  112, // 2010-2019
    104, 95,  108, 100, 92,  111, 96,  88,  108, 92,  // 2020-2029
    112, 104, 89,  108, 100, 85,  105, 96,  116, 101, // 2030-2039
    93,  112, 97,  89,  109, 100, 85,  105, 97,  109, // 2040-2049
    101, 93,  113, 97,  89,  109, 94,  113, 105, 90,  // 2050-2059
    110, 101, 86,  106, 98,  89,  102, 94,  114, 105, // 2060-2069
    90,  110, 102, 86,  106, 98,  111, 102, 94,  114, // 2070-2079
    99,  90,  110, 95,  87,  106, 91,  111, 103, 94,  // 2080-2089
    107, 99,  91,  103, 95,  115, 107, 91,  111, 103  // 2090-2099
};

void require_valid(TimeStamp timestamp) {
	if (!valid_timestamp(timestamp)) [[unlikely]]
		throw Error("Date is outside the supported calendar range");
}

constexpr std::array<TimeStamp, MAX_YEAR + 2> year_starts = [] {
	std::array<TimeStamp, MAX_YEAR + 2> starts{};
	for (int year = MIN_YEAR; year <= MAX_YEAR; ++year)
		starts[year] = (days_before_year(year) + 1) * DATE_PART;
	// Last year is partial. Supply a non-leap sentinel just beyond the last full midnight.
	starts[MAX_YEAR + 1] = MAX_DATETIME;
	return starts;
}();

static_assert(year_starts[MIN_YEAR] == MIN_DATETIME);
static_assert(year_starts.back() == MAX_DATETIME);

int month_start(int month, bool is_leap) noexcept { return month_start_value(month, is_leap); }

int month_length(int month, bool is_leap) noexcept { return month_length_value(month, is_leap); }

constexpr std::array<std::array<std::uint16_t, 366>, 2> month_days = [] {
	std::array<std::array<std::uint16_t, 366>, 2> fields{};
	for (int is_leap = 0; is_leap != 2; ++is_leap)
		for (int month = 1; month <= 12; ++month)
			for (int day = 1; day <= month_length_value(month, is_leap); ++day)
				fields[is_leap][month_start_value(month, is_leap) + day - 1] =
				    static_cast<std::uint16_t>(month * 32 + day);
	return fields;
}();

/// Compare successive year starts for a validated year, including MAX_YEAR.
static bool leap_unchecked(int year) noexcept {
	return year_starts[year + 1] - year_starts[year] == 366 * DATE_PART;
}

TimeStamp midnight(int year, int month, int day) noexcept {
	return year_starts[year] + (month_start(month, leap_unchecked(year)) + day - 1) * DATE_PART;
}

// The final year ends partway through November. Check before packing so the
// 17-bit day number cannot wrap into an earlier year.
static constexpr bool past_end(int year, int month, int day) noexcept {
	return year == MAX_YEAR && (month > NOVEMBER || (month == NOVEMBER && day > 10));
}

TimeStamp try_midnight(int year, int month, int day) noexcept {
	if (year < MIN_YEAR || year > MAX_YEAR || month < 1 || month > 12 || day < 1 ||
	    day > month_length(month, leap_unchecked(year)) || past_end(year, month, day))
		return INVALID_DATETIME;
	return midnight(year, month, day);
}

// Packed timestamps start at day one. Dividing by the average Gregorian
// year therefore estimates either the correct year or its successor.
// Check both ends of every supported year, including the partial final year.
static constexpr TimeStamp averageYear = 365 * DATE_PART + 97 * DATE_PART / 400;
static_assert([] {
	for (int y = MIN_YEAR; y <= MAX_YEAR; ++y) {
		if (year_starts[y] / averageYear != static_cast<TimeStamp>(y - MIN_YEAR) ||
		    (year_starts[y + 1] - 1) / averageYear > static_cast<TimeStamp>(y + 1 - MIN_YEAR))
			return false;
	}
	return true;
}());

static int lookupYear(TimeStamp timestamp) noexcept {
	const auto estimate = MIN_YEAR + timestamp / averageYear;
	return static_cast<int>(estimate) - (timestamp < year_starts[estimate]);
}

int year_unchecked(TimeStamp timestamp) noexcept { return lookupYear(timestamp); }

CalendarFields decode_unchecked(TimeStamp timestamp) noexcept {
	// Most dates use the estimated year's start directly. Reload only at the
	// December boundary where the estimate already names the next year.
	int year = static_cast<int>(MIN_YEAR + timestamp / averageYear);
	auto first = year_starts[year];
	if (timestamp < first) [[unlikely]]
		first = year_starts[--year];
	const int ordinal = static_cast<int>((timestamp - first) / DATE_PART);
	const bool leapYear = year_starts[year + 1] - first == 366 * DATE_PART;
	const int packed = month_days[leapYear][ordinal];
	return {year, packed / 32, packed % 32, ordinal + 1};
}

int encode_yyyymmdd(const CalendarFields &fields) noexcept {
	return 10000 * fields.year + 100 * fields.month + fields.day;
}

TimeStamp shift_days(TimeStamp timestamp, std::int64_t days) noexcept {
	if (!safe_to_decode(timestamp) || days < days_between(timestamp, MIN_DATETIME) ||
	    days > days_between(timestamp, MAX_DATETIME))
		return INVALID_DATETIME;

	return timestamp + static_cast<TimeStamp>(days) * DATE_PART;
}

TimeStamp shift_months(TimeStamp timestamp, int months, int &monthIndex) noexcept {
	if (!safe_to_decode(timestamp))
		return INVALID_DATETIME;

	const auto fields = decode_unchecked(timestamp);
	const auto index = 12 * static_cast<std::int64_t>(fields.year) + fields.month - 1 + months;
	if (index < 12 * MIN_YEAR || index >= 12 * (MAX_YEAR + 1))
		return INVALID_DATETIME;

	const int year = static_cast<int>(index) / 12;
	const int month = static_cast<int>(index) % 12 + 1;
	const int limit = month_length(month, leap_unchecked(year));
	const int day = fields.day < limit ? fields.day : limit;
	if (past_end(year, month, day))
		return INVALID_DATETIME;
	monthIndex = static_cast<int>(index);
	return midnight(year, month, day) + timestamp % DATE_PART;
}

} // namespace Gregorian

static constexpr std::int64_t nsPerDay = MAX_NANOSECOND + 1;
static constexpr TimeStamp nsPerSecond = 1'000'000'000;

/// Two-digit strings for numeric output fields.
static constexpr const char *TWO_DIGITS[] = {
    "00", "01", "02", "03", "04", "05", "06", "07", "08", "09", "10", "11", "12", "13", "14",
    "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29",
    "30", "31", "32", "33", "34", "35", "36", "37", "38", "39", "40", "41", "42", "43", "44",
    "45", "46", "47", "48", "49", "50", "51", "52", "53", "54", "55", "56", "57", "58", "59",
    "60", "61", "62", "63", "64", "65", "66", "67", "68", "69", "70", "71", "72", "73", "74",
    "75", "76", "77", "78", "79", "80", "81", "82", "83", "84", "85", "86", "87", "88", "89",
    "90", "91", "92", "93", "94", "95", "96", "97", "98", "99"};

/// Abbreviated month names indexed from one.
static constexpr const char *MONTHS[] = {"   ", "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                         "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

/// Abbreviated weekday names starting with Sunday.
static constexpr const char *DAYS[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

/// Full weekday names starting with Sunday.
static constexpr const char *DAYS_LONG[] = {"SUNDAY",   "MONDAY", "TUESDAY", "WEDNESDAY",
                                            "THURSDAY", "FRIDAY", "SATURDAY"};

/// Return a packed timestamp or INVALID_DATETIME after validating all civil fields.
static TimeStamp set(int y, int m, int d, int hour = 0, int minute = 0, int second = 0,
                     int nanosecond = 0) {
	if (static_cast<unsigned>(hour) >= 24 || static_cast<unsigned>(minute) >= 60 ||
	    static_cast<unsigned>(second) >= 60 || static_cast<unsigned>(nanosecond) >= nsPerSecond)
		return INVALID_DATETIME;
	const auto midnight = Gregorian::try_midnight(y, m, d);
	if (midnight == INVALID_DATETIME)
		return INVALID_DATETIME;
	return midnight + (3600 * hour + 60 * minute + second) * nsPerSecond + nanosecond;
}

TimeStamp make_ns(int year, int month, int day, int hour, int minute, int second, int nanosecond) {
	const auto result = set(year, month, day, hour, minute, second, nanosecond);
	if (result == INVALID_DATETIME)
		throw Error("DateTime::make_ns - Invalid date or time");
	return result;
}

/// Check the timestamp before decoding the Gregorian fields.
static inline Gregorian::CalendarFields checked_fields(TimeStamp timestamp) {
	Gregorian::require_decodable(timestamp);
	return Gregorian::decode_unchecked(timestamp);
}

TimeStamp make(const int year, const int month, const int day, const int hour, const int minute,
               const int second, const int millisecond, const bool check) {
	const TimeStamp date =
	    static_cast<unsigned>(millisecond) < 1000
	        ? set(year, month, day, hour, minute, second, millisecond * 1'000'000)
	        : INVALID_DATETIME;
	if (date == INVALID_DATETIME && check)
		throw Error("ERROR: DateTime::make - Illegal date");
	return date;
}

TimeStamp make(const std::string &date) { return parse(date); }

TimeStamp date(const std::string &date) { return parse(date); }

TimeStamp date(const int year, const int month, const int day, const bool check) {
	return set_ymd(year, month, day, check);
}

TimeStamp date(const int date, const bool check) { return from_yyyymmdd(date, check); }

TimeStamp set_ymd(int year, int month, int day, bool check) {
	const auto result = Gregorian::try_midnight(year, month, day);
	if (result == INVALID_DATETIME && check)
		throw Error("ERROR: Illegal date");
	return result;
}

TimeStamp from_yyyymmdd(int date, bool check) {
	return set_ymd(date / 10000, date / 100 % 100, date % 100, check);
}

int to_yyyymmdd(TimeStamp date) { return Gregorian::encode_yyyymmdd(checked_fields(date)); }

TimeStamp from_YYYYMMDD(int date, bool check) { return from_yyyymmdd(date, check); }

int to_YYYYMMDD(TimeStamp date) { return to_yyyymmdd(date); }

unsigned long int date(const TimeStamp datetime) { return datetime / DATE_PART; }

unsigned long int time(const TimeStamp datetime) { return datetime % DATE_PART / NS_PER_MS; }

int year(const TimeStamp datetime) {
	Gregorian::require_decodable(datetime);
	return Gregorian::lookupYear(datetime);
}

int month(const TimeStamp datetime) { return checked_fields(datetime).month; }

int day(const TimeStamp datetime) { return checked_fields(datetime).day; }

int hour(const TimeStamp datetime) { return datetime % DATE_PART / nsPerSecond / 3600; }

int minute(const TimeStamp datetime) { return datetime % DATE_PART / nsPerSecond / 60 % 60; }

int second(const TimeStamp datetime) { return datetime % DATE_PART / nsPerSecond % 60; }

int millisecond(const TimeStamp datetime) { return time(datetime) % 1000; }

int microsecond(TimeStamp datetime) { return datetime % DATE_PART / 1'000 % 1'000'000; }

int nanosecond(TimeStamp datetime) { return datetime % DATE_PART % nsPerSecond; }

int day_of_month(const TimeStamp datetime) { return DateTime::day(datetime); }

int day_of_year(const TimeStamp datetime) { return checked_fields(datetime).ordinal; }

long double fractional_day_of_year(TimeStamp datetime) {
	return day_of_year(datetime) + static_cast<long double>(datetime % DATE_PART) / nsPerDay;
}

static TimeStamp ordinal_midnight(int year, int ordinal) {
	if (year < MIN_YEAR || year > MAX_YEAR || ordinal < 1 || ordinal > 365 + Gregorian::leap(year))
		throw Error("Invalid year or day of year");
	const auto first = Gregorian::year_starts[year] / DATE_PART;
	const auto serial = first + ordinal - 1;
	if (serial > MAX_DATE)
		throw Error("Day of year outside the supported calendar range");
	return serial * DATE_PART;
}

TimeStamp from_fractional_day_of_year(int year, long double ordinal) {
	if (!(ordinal >= 1 && ordinal < 367))
		throw Error("Fractional day of year must be finite and in [1,367)");
	const int whole = static_cast<int>(ordinal);
	const auto midnight = ordinal_midnight(year, whole);
	const auto ns = std::llround((ordinal - whole) * nsPerDay);
	if (ns == nsPerDay)
		return add_nanoseconds(midnight, ns);
	return midnight + ns;
}

int day_of_year(const int year, const int month, const int day) {
	return day_of_year(set(year, month, day));
}

unsigned long int month_length(const int month, const bool leapYear) {
	return Gregorian::month_length(month, leapYear);
}

unsigned long int month_offset(const int month, const bool leapYear) {
	return Gregorian::month_start(month, leapYear);
}

unsigned long int year_offset(const int year) {
	return Gregorian::year_starts[year] / DATE_PART - 1;
}

TimeStamp now() {
	using namespace std::chrono;
	const auto now = floor<nanoseconds>(system_clock::now());
	const auto wholeSecond = floor<seconds>(now);
	const std::time_t time = system_clock::to_time_t(wholeSecond);
	std::tm local{};
	if (localtime_r(&time, &local) == nullptr)
		throw Error("ERROR: DateTime::now - Could not read local time");

	return make_ns(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday, local.tm_hour,
	               local.tm_min, local.tm_sec, int((now - wholeSecond).count()));
}

TimeStamp today() { return start_of_day(now()); }

bool is_valid_date(const TimeStamp datetime) { return Gregorian::valid_timestamp(datetime); }

bool is_valid_date(const int year, const int month, const int day) {
	return Gregorian::try_midnight(year, month, day) != INVALID_DATETIME;
}

int little_year(const int y) {
	int result = y;

	if (y > 1950 && y < 2000) {
		result = (y - 1900);
	} else if (y >= 2000 && y <= 2050) {
		result = (y - 2000);
	}

	return (result);
}

int big_year(const int y) {
	int result = y;

	if (y <= 50) {
		result = (y + 2000);
	} else if (y < 100) {
		result = (y + 1900);
	}

	return (result);
}

// Reject non-ASCII digits before using the fixed-width fast paths.
static int digits(std::string_view text, int start, int count) {
	int result = 0;
	for (int i = start; i < start + count; ++i) {
		const unsigned digit = text[i] - '0';
		if (digit > 9)
			return -1;
		result = result * 10 + static_cast<int>(digit);
	}
	return result;
}

// A TLE has eight decimal places of a nominal day. Keep all conversion
// and rounding in integer nanoseconds, independent of UTC leap history.
static constexpr TimeStamp tleTick = nsPerDay / 100'000'000;

TimeStamp parse_tle_epoch(std::string_view text) {
	if (text.starts_with("1 ")) {
		if (text.ends_with('\n'))
			text.remove_suffix(1);
		if (text.ends_with('\r'))
			text.remove_suffix(1);
		if (text.size() != 69 || text[17] != ' ' || text[32] != ' ')
			throw Error("Invalid TLE first line");
		text = text.substr(18, 14);
	}
	if (text.size() != 14 || text[5] != '.')
		throw Error("Expected TLE epoch YYDDD.dddddddd");
	const int yy = digits(text, 0, 2);
	const int ordinal = digits(text, 2, 3);
	const int fraction = digits(text, 6, 8);
	if (yy < 0 || fraction < 0)
		throw Error("Invalid TLE epoch digit");
	const int year = yy < 57 ? 2000 + yy : 1900 + yy;
	return ordinal_midnight(year, ordinal) + fraction * tleTick;
}

std::string format_tle_epoch(TimeStamp datetime) {
	Gregorian::require_valid(datetime);
	if (datetime < Gregorian::year_starts[1957] || datetime >= Gregorian::year_starts[2057])
		throw Error("TLE epochs require a UTC year from 1957 through 2056");
	auto fraction = (datetime % DATE_PART + tleTick / 2) / tleTick;
	if (fraction == 100'000'000) {
		datetime = start_of_day(datetime) + DATE_PART;
		if (datetime == Gregorian::year_starts[2057])
			throw Error("Rounded TLE epoch exceeds the two-digit year range");
		fraction = 0;
	}
	const auto fields = Gregorian::decode_unchecked(datetime);
	std::string text("00000.00000000");
	std::memcpy(text.data(), TWO_DIGITS[fields.year % 100], 2);
	text[2] += fields.ordinal / 100;
	std::memcpy(text.data() + 3, TWO_DIGITS[fields.ordinal % 100], 2);
	for (int i = 12; i >= 6; i -= 2) {
		std::memcpy(text.data() + i, TWO_DIGITS[fraction % 100], 2);
		fraction /= 100;
	}
	return text;
}

static TimeStamp parseTimestamp(std::string_view text) {
	if ((text.size() != 21 && text.size() != 24 && text.size() != 27) || text[8] != 'T' ||
	    text[11] != ':' || text[14] != ':' || text[17] != '.')
		return INVALID_DATETIME;
	const int year = digits(text, 0, 4), month = digits(text, 4, 2), day = digits(text, 6, 2);
	const int hour = digits(text, 9, 2), minute = digits(text, 12, 2), second = digits(text, 15, 2);
	const int width = static_cast<int>(text.size()) - 18;
	const int fraction = digits(text, 18, width);
	if ((year | month | day | hour | minute | second | fraction) < 0)
		return INVALID_DATETIME;
	const int scale = width == 3 ? 1'000'000 : width == 6 ? 1'000 : 1;
	return make_ns(year, month, day, hour, minute, second, fraction * scale);
}

static std::string upperWithoutSpaces(std::string_view text) {
	std::string result;
	result.reserve(text.size());
	for (const char ch : text)
		if (!Parsing::asciiSpace(ch))
			result.push_back(Parsing::asciiUpper(ch));
	return result;
}

static bool parseInt(std::string_view text, int &value) noexcept {
	if (text.empty())
		return false;
	const auto end = text.data() + text.size();
	const auto result = std::from_chars(text.data(), end, value);
	return result.ec == std::errc{} && result.ptr == end;
}

TimeStamp parse(const std::string &input) {
	using namespace Parsing;
	if (input.size() >= 21) {
		if (const auto stamp = parseTimestamp(input); stamp != INVALID_DATETIME)
			return stamp;
	}
	if (input.size() == 10 && input[4] == '-' && input[7] == '-') {
		const int year = digits(input, 0, 4), month = digits(input, 5, 2),
		          day = digits(input, 8, 2);
		if ((year | month | day) >= 0)
			return set_ymd(year, month, day);
	}
	const std::string_view raw(input);
	const bool compactWidth = raw.size() == 8;
	const auto candidate = compactWidth ? raw : trimAscii(raw);
	if (candidate.size() == 8) {
		const int year = digits(candidate, 0, 4), month = digits(candidate, 4, 2),
		          day = digits(candidate, 6, 2);
		if ((year | month | day) >= 0)
			return set_ymd(year, month, day);
	}

	if (raw.size() >= 21 && raw.find(':') != std::string_view::npos) {
		if (const auto stamp = parseTimestamp(upperWithoutSpaces(input)); stamp != INVALID_DATETIME)
			return stamp;
	}

	auto text = compactWidth ? trimAscii(raw) : candidate;
	std::array<std::string_view, 3> fields;
	char separator = 0;
	const auto fail = [&] { throw Error("Invalid date: " + input); };
	const auto letter = [](char ch) {
		const char upper = asciiUpper(ch);
		return upper >= 'A' && upper <= 'Z';
	};

	for (std::size_t i = 0; i < fields.size(); ++i) {
		if (text.empty())
			fail();
		const bool digits = asciiDigit(text.front());
		std::size_t length = 0;
		while (length < text.size() && (digits ? asciiDigit(text[length]) : letter(text[length])))
			++length;
		if (length == 0)
			fail();
		fields[i] = text.substr(0, length);
		text = trimAscii(text.substr(length));
		if (i + 1 < fields.size() && !text.empty() &&
		    (text.front() == '-' || text.front() == '.' || text.front() == '/')) {
			if (separator && separator != text.front())
				fail();
			separator = text.front();
			text = trimAscii(text.substr(1));
		}
	}
	if (!text.empty())
		fail();

	int first, last;
	if (!parseInt(fields[0], first) || !parseInt(fields[2], last))
		fail();
	int mm = 0;
	if (!parseInt(fields[1], mm)) {
		static constexpr std::array<std::string_view, 12> fullNames{
		    "January", "February", "March",     "April",   "May",      "June",
		    "July",    "August",   "September", "October", "November", "December"};
		for (std::size_t i = 0; i < fullNames.size(); ++i) {
			if (asciiEqual(fields[1], fullNames[i]) ||
			    asciiEqual(fields[1], fullNames[i].substr(0, 3))) {
				mm = static_cast<int>(i) + 1;
				break;
			}
		}
		if (mm == 0)
			fail();
		return set_ymd(fields[2].size() <= 2 ? big_year(last) : last, mm, first);
	}

	if (fields[0].size() == 4)
		return set_ymd(first, mm, last);
	const int yy = fields[2].size() <= 2 ? big_year(last) : last;
	if (separator == '/' && first <= 12)
		return set_ymd(yy, first, mm);
	return set_ymd(yy, mm, first);
}

TimeStamp from_string(const std::string &date) { return parse(date); }

/// The original to_s styles write the month of May in uppercase.
static std::string format_date(TimeStamp date, DateFormat format, bool upperMay) {
	if (!Gregorian::valid_timestamp(date))
		return "InvalidDay";

	const auto [year, month, day, ordinal] = Gregorian::decode_unchecked(date);
	char buffer[11];
	char *out = buffer;
	const auto digits = [&](int value) {
		std::memcpy(out, TWO_DIGITS[value], 2);
		out += 2;
	};
	const auto fourDigitYear = [&] {
		digits(year / 100);
		digits(year % 100);
	};

	switch (format) {
	case Format_Matlab:
	case Format_Matlab_Terse:
		digits(day);
		if (format == Format_Matlab)
			*out++ = '-';
		std::memcpy(out, upperMay && month == MAY ? "MAY" : MONTHS[month], 3);
		out += 3;
		if (format == Format_Matlab)
			*out++ = '-';
		fourDigitYear();
		break;
	case Format_Full:
		digits(month);
		*out++ = '/';
		digits(day);
		*out++ = '/';
		fourDigitYear();
		break;
	case Format_European:
	case Format_Finnish: {
		const char separator = format == Format_Finnish ? '.' : '/';
		digits(day);
		*out++ = separator;
		digits(month);
		*out++ = separator;
		fourDigitYear();
		break;
	}
	default:
		fourDigitYear();
		digits(month);
		digits(day);
		break;
	}
	return std::string(buffer, out);
}

std::string to_string(TimeStamp date, DateFormat format) {
	return format_date(date, format, false);
}

std::string to_s(const TimeStamp datetime) {
	return to_s(datetime, datetime % DATE_PART == 0 ? FORMAT_SUMMIT : FORMAT_DATETIME);
}

std::string to_s(TimeStamp date, Format format) {
	if (format != FORMAT_DATETIME) {
		switch (format) {
		case FORMAT_MATLAB:
			return format_date(date, Format_Matlab, true);
		case FORMAT_MATLAB_TEFSE:
			return format_date(date, Format_Matlab_Terse, true);
		case FORMAT_FULL:
			return to_string(date, Format_Full);
		case FORMAT_EUROPEAN:
			return to_string(date, Format_European);
		case FORMAT_FINNISH:
			return to_string(date, Format_Finnish);
		default:
			return to_string(date, Format_Summit);
		}
	}
	if (!is_valid_date(date))
		return "InvalidDay";
	const auto civil = Gregorian::decode_unchecked(date);
	const auto ms = time(date);
	char buffer[27];
	const auto digits = [&](int offset, int value) {
		std::memcpy(buffer + offset, TWO_DIGITS[value], 2);
	};
	digits(0, civil.year / 100);
	digits(2, civil.year % 100);
	digits(4, civil.month);
	digits(6, civil.day);
	buffer[8] = 'T';
	digits(9, ms / 3600000);
	buffer[11] = ':';
	digits(12, ms / 60000 % 60);
	buffer[14] = ':';
	digits(15, ms / 1000 % 60);
	buffer[17] = '.';
	buffer[18] = static_cast<char>('0' + ms / 100 % 10);
	digits(19, ms % 100);
	const unsigned subms = date % DATE_PART % NS_PER_MS;
	if (subms == 0)
		return std::string(buffer, 21);
	buffer[21] = static_cast<char>('0' + subms / 100'000);
	digits(22, subms / 1'000 % 100);
	if (subms % 1'000 == 0)
		return std::string(buffer, 24);
	buffer[24] = static_cast<char>('0' + subms / 100 % 10);
	digits(25, subms % 100);
	return std::string(buffer, 27);
}

void get_ymd(TimeStamp date, int &year, int &month, int &day) { get(date, year, month, day); }

void get(const TimeStamp datetime, int &year, int &month, int &day) {
	const auto fields = checked_fields(datetime);
	year = fields.year;
	month = fields.month;
	day = fields.day;
}

// The 17-bit day field permits a direct lookup of all three civil fields.
// Generate it at compile time. Day zero is reserved and the final year is partial.
static constexpr auto packedDates = [] {
	std::array<std::uint32_t, MAX_DATE + 1> result{};
	// Use a pointer here to stay within default C++23 constexpr step budgets.
	auto *entries = result.data();
	unsigned index = MIN_DATE;
	for (int year = MIN_YEAR; year <= MAX_YEAR; ++year) {
		for (int month = 1; month <= 12; ++month) {
			const auto length = Gregorian::month_length_value(month, Gregorian::leap(year));
			for (int day = 1; day <= length && index <= MAX_DATE; ++day)
				entries[index++] = (year << 9) | (month << 5) | day;
		}
	}
	return result;
}();
static_assert(packedDates[MIN_DATE] == ((1900u << 9) | (1u << 5) | 1u));
static_assert(packedDates[MAX_DATE] == ((2258u << 9) | (11u << 5) | 10u));

static inline void unpack_date(TimeStamp datetime, int &year, int &month, int &day) {
	Gregorian::require_decodable(datetime);
	const auto packed = packedDates[datetime / DATE_PART];
	year = packed >> 9;
	month = (packed >> 5) & 15;
	day = packed & 31;
}

void get(const TimeStamp datetime, int &year, int &month, int &day, int &hour, int &minute,
         int &second, int &millisecond) {
	unpack_date(datetime, year, month, day);

	// Split elapsed units independently so each quotient can be reused.
	const auto ms = static_cast<unsigned>((datetime % DATE_PART) / NS_PER_MS);
	const unsigned hours = ms / 3'600'000;
	const unsigned minutes = ms / 60'000;
	const unsigned seconds = ms / 1'000;
	hour = hours;
	minute = minutes - 60 * hours;
	second = seconds - 60 * minutes;
	millisecond = ms - 1'000 * seconds;
}

void get_ns(const TimeStamp datetime, int &year, int &month, int &day, int &hour, int &minute,
            int &second, int &nanosecond) {
	unpack_date(datetime, year, month, day);

	const auto ns = datetime % DATE_PART;
	const auto seconds = static_cast<unsigned>(ns / nsPerSecond);
	const auto minutes = seconds / 60;
	const auto hours = seconds / 3'600;
	hour = hours;
	minute = minutes - 60 * hours;
	second = seconds - 60 * minutes;
	nanosecond = static_cast<unsigned>(ns - seconds * nsPerSecond);
}

int days_in_month(const int year, const int month) {
	if (year < MIN_YEAR || year > MAX_YEAR || month < JANUARY || month > DECEMBER) {
		throw Error("ERROR: DateTime::days_in_month - Invalid year or month");
	}
	return month_length(month, is_leap_year(year));
}

int days_in_month(TimeStamp date) {
	const auto civil = checked_fields(date);
	return Gregorian::month_length(civil.month, Gregorian::leap(civil.year));
}

TimeStamp last_date_in_month(TimeStamp date) {
	const auto civil = checked_fields(date);
	return add_days(date,
	                Gregorian::month_length(civil.month, Gregorian::leap(civil.year)) - civil.day);
}

TimeStamp first_date_in_month(TimeStamp date) {
	return date - (checked_fields(date).day - 1) * DATE_PART;
}

bool is_day_in_month(int year, int month, int day) { return is_valid_date(year, month, day); }

bool is_week_day(TimeStamp date) { return !is_weekend(date); }

int day_of_week(const std::string &day) {
	const auto text = Parsing::trimAscii(day);
	if (text.size() < 3)
		return 0;
	for (int index = 0; index < 7; ++index)
		if (Parsing::asciiEqual(text.substr(0, 3), DAYS[index]))
			return index + 1;
	return 0;
}

std::string day_of_week_short_name(int day) {
	return day < SUNDAY || day > SATURDAY ? "NaD" : DAYS[day - 1];
}

std::string day_of_week_name(int day) {
	static constexpr const char *names[] = {"Sunday",   "Monday", "Tuesday", "Wednesday",
	                                        "Thursday", "Friday", "Saturday"};
	return day < SUNDAY || day > SATURDAY ? "Unknown" : names[day - 1];
}

std::string day_of_weekName(int day) {
	return day < SUNDAY || day > SATURDAY ? "Unknown" : DAYS_LONG[day - 1];
}

TimeStamp third_wednesday_of_month(TimeStamp date) {
	const TimeStamp first = first_date_in_month(date);
	const auto offset =
	    static_cast<TimeStamp>((WEDNESDAY - Gregorian::weekday_unchecked(first) + 7) % 7);
	return add_days(first, 14 + static_cast<int>(offset));
}

int easter_monday(int year) {
	if (year < Gregorian::firstCalendarYear || year > Gregorian::lastCalendarYear)
		throw Error("Easter Monday is available for years 1900 through 2099");
	return Gregorian::easter_mondays[year - Gregorian::firstCalendarYear];
}

// Split the offset before scaling to avoid overflow, including INT64_MIN.
// The signed remainder is strictly less than a day in magnitude.
template <std::int64_t nsPerUnit>
static TimeStamp add_elapsed(TimeStamp datetime, std::int64_t units) {
	constexpr auto unitsPerDay = nsPerDay / nsPerUnit;
	static_assert(nsPerDay % nsPerUnit == 0);
	Gregorian::require_valid(datetime);
	auto day = static_cast<std::int64_t>(datetime / DATE_PART) + units / unitsPerDay;
	auto clock = static_cast<std::int64_t>(datetime % DATE_PART) + units % unitsPerDay * nsPerUnit;
	if (clock < 0) {
		--day;
		clock += nsPerDay;
	} else if (clock >= nsPerDay) {
		++day;
		clock -= nsPerDay;
	}
	if (day < MIN_DATE || day > MAX_DATE)
		throw Error("Date arithmetic - Date out of bounds");
	return static_cast<TimeStamp>(day) * DATE_PART + clock;
}

TimeStamp add_nanoseconds(TimeStamp datetime, std::int64_t nanoseconds) {
	return add_elapsed<1>(datetime, nanoseconds);
}

TimeStamp add_microseconds(TimeStamp datetime, std::int64_t microseconds) {
	return add_elapsed<1'000>(datetime, microseconds);
}

TimeStamp add_milliseconds(TimeStamp datetime, int milliseconds) {
	Gregorian::require_valid(datetime);
	// A 25-day bias keeps the remainder nonnegative for every signed 32-bit offset.
	constexpr TimeStamp bias = 25;
	const TimeStamp clock = datetime % DATE_PART + bias * nsPerDay +
	                        static_cast<std::int64_t>(milliseconds) * 1'000'000;
	const TimeStamp day = datetime / DATE_PART + clock / nsPerDay - bias;
	if (day - MIN_DATE >= MAX_DATE)
		throw Error("Date arithmetic - Date out of bounds");
	return day * DATE_PART + clock % nsPerDay;
}

TimeStamp add_seconds(TimeStamp datetime, int seconds) {
	return add_elapsed<nsPerSecond>(datetime, seconds);
}

TimeStamp add_minutes(TimeStamp datetime, int minutes) {
	return add_elapsed<60 * nsPerSecond>(datetime, minutes);
}

TimeStamp add_hours(TimeStamp datetime, int hours) {
	return add_elapsed<3600 * nsPerSecond>(datetime, hours);
}

TimeStamp add_days(const TimeStamp datetime, const int days) {
	const TimeStamp result = Gregorian::shift_days(datetime, days);
	if (result == INVALID_DATETIME)
		throw Error("ERROR: Date arithmetic - Date out of bounds");
	return result;
}

TimeStamp add_weeks(TimeStamp date, int weeks, int targetDay, bool nearest) {
	if (targetDay < 0 || targetDay > SATURDAY)
		throw Error("Target weekday must be in the range 1 to 7, or zero for no target");

	std::int64_t offset = 7 * static_cast<std::int64_t>(weeks);
	if (targetDay != 0) {
		int delta = targetDay - week_day(date);
		if (nearest && delta > 3)
			delta -= 7;
		else if (nearest && delta < -3)
			delta += 7;
		offset += delta;
	}
	const auto shifted = Gregorian::shift_days(date, offset);
	if (shifted == INVALID_DATETIME)
		throw Error("Week adjustment is outside the supported calendar range");
	return shifted;
}

TimeStamp add_months(TimeStamp date, int months, int targetDay, bool nearest) {
	if (targetDay < 0 || targetDay > 31)
		throw Error("Target day must be in the range 1 to 31, or zero for no target");
	int index;
	const TimeStamp shifted = Gregorian::shift_months(date, months, index);
	if (shifted == INVALID_DATETIME)
		throw Error("Month adjustment is outside the supported calendar range");
	if (targetDay == 0)
		return shifted;

	const auto candidateIn = [targetDay, shifted](int year, int month) {
		const int day = std::min(targetDay, Gregorian::month_length(month, Gregorian::leap(year)));
		if (Gregorian::past_end(year, month, day))
			return INVALID_DATETIME;
		return Gregorian::midnight(year, month, day) + shifted % DATE_PART;
	};

	const TimeStamp central = candidateIn(index / 12, index % 12 + 1);
	TimeStamp best = central;
	if (nearest) {
		const auto distance = [shifted](TimeStamp candidate) {
			return std::max(candidate, shifted) - std::min(candidate, shifted);
		};
		for (const int adjacent : {index - 1, index + 1}) {
			if (adjacent < 12 * MIN_YEAR || adjacent >= (MAX_YEAR + 1) * 12)
				continue;
			const TimeStamp candidate = candidateIn(adjacent / 12, adjacent % 12 + 1);
			if (candidate == INVALID_DATETIME)
				continue;
			if (best == INVALID_DATETIME || distance(candidate) < distance(best) ||
			    (distance(candidate) == distance(best) && best == central))
				best = candidate;
		}
	}
	if (best == INVALID_DATETIME)
		throw Error("Target day is outside the supported calendar range");
	return best;
}

TimeStamp add_years(const TimeStamp date, const int years, const int targetDay,
                    const bool nearest) {
	if (years < MIN_YEAR - MAX_YEAR || years > MAX_YEAR - MIN_YEAR) {
		throw Error("ERROR: DateTime::add_years - Date out of bounds");
	}
	return add_months(date, years * 12, targetDay, nearest);
}

bool is_end_of_february(const int year, const int month, const int day) {
	return month == 2 && day == (Gregorian::leap(year) ? 29 : 28);
}

// Count days excluding February 29.
int non_leap_days(TimeStamp start, TimeStamp end) {
	Gregorian::require_decodable(start);
	Gregorian::require_decodable(end);
	if (days_between(start, end) < 0)
		throw Error("NL/365 start date must not follow the end date");

	const auto leapsThrough = [](TimeStamp date) {
		const int year = Gregorian::year_unchecked(date);
		return Gregorian::days_before_year(year) - 365 * year +
		       (Gregorian::leap(year) && days_between(Gregorian::year_starts[year], date) >= 59);
	};
	return static_cast<int>(days_between(start, end)) - (leapsThrough(end) - leapsThrough(start));
}

} // namespace EFS::DateTime
