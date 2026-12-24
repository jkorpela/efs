# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : datetime.py
# * Date    : 12/22/2026
# * Author  : Juha Korpela
# *
# * SPDX-License-Identifier: MIT
# *
# *******************************************************************************
# *
# * This software is licensed under the MIT License. Permission is granted to
# * use, copy, modify, merge, publish, distribute, sublicense, and sell copies
# * of this software, subject to the terms and conditions of the MIT License.
# * All copies or substantial portions of this software must retain the
# * copyright and permission notices. For the full license text, see the
# * accompanying LICENSE file or visit https://opensource.org/license/mit.
# *
# * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# * THE SOFTWARE.
# *
# ******************************************************************************/

from pathlib import Path
import sys

if "efs" not in sys.modules:
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "build/python"))
import efs

# Example datetime_add_hours
# Shift by a signed number of hours across midnight. Each civil day has 24 hours.

dt = efs.DateTime
stamp = dt.parse("20240229T23:59:59.999")
print(dt.to_s(dt.add_hours(stamp, 1)))  # => 20240301T00:59:59.999

# Example datetime_add_microseconds
# Shift by signed microseconds, preserving any remaining nanoseconds.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123456789")
print(dt.to_s(dt.add_microseconds(stamp, 1)))  # => 20240229T12:30:45.123457789

# Example datetime_add_milliseconds
# Shift by a signed number of milliseconds across midnight. Each civil day has 24 hours.

dt = efs.DateTime
stamp = dt.parse("20240229T23:59:59.999")
print(dt.to_s(dt.add_milliseconds(stamp, 250)))  # => 20240301T00:00:00.249

# Example datetime_add_minutes
# Shift by a signed number of minutes across midnight. Each civil day has 24 hours.

dt = efs.DateTime
stamp = dt.parse("20240229T23:59:59.999")
print(dt.to_s(dt.add_minutes(stamp, 1)))  # => 20240301T00:00:59.999

# Example datetime_add_nanoseconds
# Shift by signed nanoseconds, carrying across midnight.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123456789")
print(dt.to_s(dt.add_nanoseconds(stamp, 1)))  # => 20240229T12:30:45.123456790

# Example datetime_add_seconds
# Shift by a signed number of seconds across midnight. Each civil day has 24 hours.

dt = efs.DateTime
stamp = dt.parse("20240229T23:59:59.999")
print(dt.to_s(dt.add_seconds(stamp, 1)))  # => 20240301T00:00:00.999

# Example datetime_big_year
# Expand 0 through 50 into 2000 through 2050 and 51 through 99 into 1951 through 1999.

dt = efs.DateTime
print(dt.big_year(50))  # => 2050
print(dt.big_year(51))  # => 1951

# Example datetime_date
# Parse text or construct midnight from civil fields or an eight-digit integer. A single
# integer at least MIN_DATETIME selects the packed timestamp overload and returns its one-
# based day number. Pass False for check to return zero on invalid fields.

dt = efs.DateTime
leap_day = dt.date(2024, 2, 29)
print(dt.date("2024-02-29") == leap_day)  # => True
print(dt.date(20240229) == leap_day)  # => True
print(dt.date(leap_day) == dt.day_number(leap_day))  # => True
print(dt.date(20230229, False))  # => 0

# Example datetime_day
# Return the day of the month starting at one.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.day(stamp))  # => 29

# Example datetime_day_number
# Extract the one-based day count since 1900-01-01 without validating the
# timestamp.

dt = efs.DateTime
print(dt.day_number(dt.MIN_DATETIME))  # => 1
print(dt.day_number(dt.make(1900, 1, 2, 12)))  # => 2

# Example datetime_day_of_month
# Return the one-based calendar day within its month.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.day_of_month(stamp))  # => 29

# Example datetime_day_of_week
# Look up a weekday by the first three letters of its English name. An unknown name returns
# zero.

dt = efs.DateTime
print(dt.day_of_week("Thursday") == efs.THURSDAY)  # => True
print(dt.day_of_week("xyz"))  # => 0

# Example datetime_day_of_week_name
# Return the English name for a Sunday-based weekday number. An invalid number yields
# "Unknown".

dt = efs.DateTime
print(dt.day_of_week_name(efs.THURSDAY))  # => Thursday

# Example datetime_day_of_week_name_upper
# Return the uppercase English name for a Sunday-based weekday number. An invalid number
# yields "Unknown".

dt = efs.DateTime
print(dt.day_of_week_name_upper(efs.THURSDAY))  # => THURSDAY

# Example datetime_day_of_week_short_name
# Return the three-letter English abbreviation for a Sunday-based weekday number. An invalid
# number yields "NaD".

dt = efs.DateTime
print(dt.day_of_week_short_name(efs.THURSDAY))  # => Thu

# Example datetime_day_of_year
# Return the ordinal day within the year. January 1 is day one.

dt = efs.DateTime
stamp = dt.date(20240229)
print(dt.day_of_year(stamp))  # => 60
print(dt.day_of_year(2023, 2, 28))  # => 59

# Example datetime_days_in_month
# Return the number of days in a month, accounting for leap years. Invalid months raise
# efs.Error.

dt = efs.DateTime
stamp = dt.date(20240229)
print(dt.days_in_month(stamp))  # => 29
print(dt.days_in_month(2023, 2))  # => 28

# Example datetime_easter_monday
# Return the one-based day of the year for Easter Monday. Calendar years outside 1900
# through 2099 raise efs.Error.

dt = efs.DateTime
ordinal = dt.easter_monday(2024)
print(ordinal)  # => 92
print(dt.to_s(dt.add_days(dt.date(20240101), ordinal - 1)))  # => 20240401

# Example datetime_first_date_in_month
# Move to the first calendar day of the same month, preserving the time of day.

dt = efs.DateTime
stamp = dt.make(2024, 2, 10, 12, 30)
print(dt.to_s(dt.first_date_in_month(stamp)))  # => 20240201T12:30:00.000

# Example datetime_from_string
# Parse a date or timestamp using the same rules as parse. A missing time means midnight.

dt = efs.DateTime
print(dt.get(dt.from_string("29-Feb-2024")))  # => [2024, 2, 29, 0, 0, 0, 0]

# Example datetime_from_yyyymmdd
# Convert a decimal YYYYMMDD integer to a packed timestamp at midnight. Invalid dates raise
# efs.Error when checked and return zero otherwise.

dt = efs.DateTime
print(dt.to_s(dt.from_yyyymmdd(20240229)))  # => 20240229
print(dt.from_yyyymmdd(20230229, False))  # => 0

# Example datetime_get
# Return year, month, day, hour, minute, second and millisecond in order. Choose 3 for just
# the civil date or 7 for all fields. Other field counts raise ValueError.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.get(stamp))  # => [2024, 2, 29, 12, 30, 45, 123]
print(dt.get(stamp, 3))  # => [2024, 2, 29]

# Example datetime_get_ns
# Return year, month, day, hour, minute, second and nanosecond in order.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123456789")
print(dt.get_ns(stamp))  # => [2024, 2, 29, 12, 30, 45, 123456789]

# Example datetime_get_ymd
# Return the calendar year, month and day, ignoring any time fields.

dt = efs.DateTime
stamp = dt.make(2024, 2, 29, 17, 30)
print(dt.get_ymd(stamp))  # => [2024, 2, 29]

# Example datetime_gregorian_days_before_year
# Count complete days before January 1 of the given year, starting at 1900-01-01. Supported
# years run from 1900 to 2258.

g = efs.DateTime.Gregorian
print(g.days_before_year(1900))  # => 0
print(g.days_before_year(1901))  # => 365

# Example datetime_gregorian_decode_unchecked
# Extract the year, month, day and one-based day of year. Python validates the timestamp
# before calling the unchecked C++ helper.

dt = efs.DateTime
g = efs.DateTime.Gregorian
stamp = dt.date(20240229)
print(g.decode_unchecked(stamp))  # => [2024, 2, 29, 60]

# Example datetime_gregorian_encode_yyyymmdd
# Convert a decoded list of year, month, day and ordinal to a decimal YYYYMMDD integer. The
# date comes from the first three fields.

g = efs.DateTime.Gregorian
fields = [2024, 2, 29, 60]
print(g.encode_yyyymmdd(fields))  # => 20240229

# Example datetime_gregorian_leap
# Apply the Gregorian divisibility rules to a year.

g = efs.DateTime.Gregorian
print(g.leap(2000))  # => True
print(g.leap(2100))  # => False

# Example datetime_gregorian_midnight
# Pack a valid date at midnight. The Python binding checks the fields before invoking the
# native helper.

dt = efs.DateTime
g = efs.DateTime.Gregorian
stamp = g.midnight(2024, 2, 29)
print(dt.to_s(stamp))  # => 20240229

# Example datetime_gregorian_month_length
# Return the length of a month from 1 through 12 given the leap-year flag.

g = efs.DateTime.Gregorian
print(g.month_length(2, True))  # => 29
print(g.month_length(2, False))  # => 28

# Example datetime_gregorian_month_start
# Count complete days from January 1 to the start of a month from 1 through 12.

g = efs.DateTime.Gregorian
print(g.month_start(3, True))  # => 60
print(g.month_start(3, False))  # => 59

# Example datetime_gregorian_require_valid
# Return None for a valid timestamp. An invalid packed value raises efs.Error.

dt = efs.DateTime
g = efs.DateTime.Gregorian
print(g.require_valid(dt.date(20240229)))  # => None
try:
    g.require_valid(dt.INVALID_DATETIME)
except efs.Error as error:
    print(type(error).__name__)  # => Error

# Example datetime_gregorian_shift_days
# Shift by whole days while preserving time. Return zero if the input or result is outside
# the timestamp range.

dt = efs.DateTime
g = efs.DateTime.Gregorian
start = dt.make(2024, 3, 1, 12)
print(dt.to_s(g.shift_days(start, -1)))  # => 20240229T12:00:00.000
print(g.shift_days(dt.MIN_DATETIME, -1))  # => 0

# Example datetime_gregorian_shift_months
# Shift by months, clamping the day to month end. Return the timestamp and the zero-based
# month index since January of year zero. Failure returns [0, -1].

dt = efs.DateTime
g = efs.DateTime.Gregorian
stamp, index = g.shift_months(dt.date(20240131), 1)
print(dt.to_s(stamp))  # => 20240229
print(index)  # => 24289
print(g.shift_months(dt.MIN_DATETIME, -1))  # => [0, -1]

# Example datetime_gregorian_try_midnight
# Pack a date at midnight or return INVALID_DATETIME for invalid fields.

dt = efs.DateTime
g = efs.DateTime.Gregorian
print(g.try_midnight(2024, 2, 29) == dt.date(20240229))  # => True
print(g.try_midnight(2023, 2, 29))  # => 0

# Example datetime_gregorian_valid_timestamp
# Check both the supported day range and the nanoseconds since midnight.

dt = efs.DateTime
g = efs.DateTime.Gregorian
print(g.valid_timestamp(dt.date(20240229)))  # => True
print(g.valid_timestamp(dt.INVALID_DATETIME))  # => False

# Example datetime_gregorian_weekday_unchecked
# Extract the weekday number with Sunday equal to one. Python validates the timestamp before
# calling the unchecked C++ helper.

dt = efs.DateTime
g = efs.DateTime.Gregorian
stamp = dt.date(20240229)
print(g.weekday_unchecked(stamp))  # => 5

# Example datetime_gregorian_year_unchecked
# Extract the calendar year. Python validates the timestamp before calling the unchecked C++
# helper.

dt = efs.DateTime
g = efs.DateTime.Gregorian
stamp = dt.date(20240229)
print(g.year_unchecked(stamp))  # => 2024

# Example datetime_hour
# Return the hour on the 24-hour clock.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.hour(stamp))  # => 12

# Example datetime_is_day_in_month
# Check whether a day exists in the given month and year.

dt = efs.DateTime
print(dt.is_day_in_month(2024, 2, 29))  # => True
print(dt.is_day_in_month(2023, 2, 29))  # => False

# Example datetime_is_end_of_february
# Check whether the day is the final day of February for that year.

dt = efs.DateTime
print(dt.is_end_of_february(2024, 2, 28))  # => False
print(dt.is_end_of_february(2024, 2, 29))  # => True

# Example datetime_is_leap_year
# Apply the Gregorian leap-year rule, including the century exception.

dt = efs.DateTime
print(dt.is_leap_year(1900))  # => False
print(dt.is_leap_year(2000))  # => True

# Example datetime_is_valid_date
# Check the year, month and day or validate a packed timestamp including its time fields.

dt = efs.DateTime
stamp = dt.date(20240229)
print(dt.is_valid_date(stamp))  # => True
print(dt.is_valid_date(2023, 2, 29))  # => False

# Example datetime_is_week_day
# Check for Monday through Friday.

dt = efs.DateTime
july_fourth = dt.date(20240704)
print(dt.is_week_day(july_fourth))  # => True

# Example datetime_is_weekend
# Check whether the date falls on Saturday or Sunday.

dt = efs.DateTime
print(dt.is_weekend(dt.date(20240601)))  # => True

# Example datetime_last_date_in_month
# Move to the last calendar day of the same month, preserving the time of day.

dt = efs.DateTime
stamp = dt.make(2024, 2, 10, 12, 30)
print(dt.to_s(dt.last_date_in_month(stamp)))  # => 20240229T12:30:00.000

# Example datetime_little_year
# Reduce years 1951 through 2050 to two digits. Other years pass through unchanged.

dt = efs.DateTime
print(dt.little_year(2024))  # => 24
print(dt.little_year(2051))  # => 2051

# Example datetime_make
# Build a packed timestamp. Hours run from 0 to 23 and milliseconds from 0 to 999. Invalid
# fields raise efs.Error unless check is False, which returns zero. The text form uses
# parse.

dt = efs.DateTime
stamp = dt.make(2024, 2, 29, 12, 30, 45, 123)
print(dt.to_s(stamp))  # => 20240229T12:30:45.123
print(dt.get_ymd(dt.make("29-Feb-2024")))  # => [2024, 2, 29]
print(dt.make(2023, 2, 29, 0, 0, 0, 0, False))  # => 0

# Example datetime_make_ns
# Build a timestamp with a fractional second from 0 to 999,999,999 nanoseconds.

dt = efs.DateTime
print(dt.to_s(dt.make_ns(2024, 2, 29, 12, 30, 45, 123456789)))  # => 20240229T12:30:45.123456789

# Example datetime_microsecond
# Return whole microseconds within the second, from 0 to 999,999.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123456789")
print(dt.microsecond(stamp))  # => 123456

# Example datetime_millisecond
# Return the millisecond within the current second.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.millisecond(stamp))  # => 123

# Example datetime_minute
# Return the minute within the current hour.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.minute(stamp))  # => 30

# Example datetime_month
# Return the month number, from 1 through 12.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.month(stamp))  # => 2

# Example datetime_month_length
# Return the length of a month from 1 through 12 given the leap-year flag.

dt = efs.DateTime
print(dt.month_length(2, True))  # => 29
print(dt.month_length(2, False))  # => 28

# Example datetime_month_offset
# Count complete days from January 1 to the start of a month from 1 through 12.

dt = efs.DateTime
print(dt.month_offset(3, True))  # => 60
print(dt.month_offset(3, False))  # => 59

# Example datetime_nanosecond
# Return nanoseconds within the second, from 0 to 999,999,999.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123456789")
print(dt.nanosecond(stamp))  # => 123456789

# Example datetime_non_leap_days
# Count days in a forward interval, skipping any February 29 after the start through the end
# date.

dt = efs.DateTime
print(dt.non_leap_days(dt.date(20240228), dt.date(20240301)))  # => 1

# Example datetime_now
# Read local date and time at system clock resolution. Packed timestamps do not store a time
# zone.

dt = efs.DateTime
now = dt.now()
print(dt.is_valid_date(now))  # => True
print(len(dt.get(now)))  # => 7

# Example datetime_parse
# Parse a compact or hyphenated date, a named month, a numeric date with slashes or dots, or
# a timestamp with 3, 6 or 9 fractional digits. Ambiguous slash dates use the month first. Invalid input
# raises efs.Error.

dt = efs.DateTime
print(dt.get(dt.parse("20240229T12:30:45.123")))  # => [2024, 2, 29, 12, 30, 45, 123]
print(dt.get_ymd(dt.parse("03/04/2024")))  # => [2024, 3, 4]

# Example datetime_second
# Return the whole second within the current minute.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.second(stamp))  # => 45

# Example datetime_set_ymd
# Construct midnight from civil fields. Invalid dates raise efs.Error or return zero when
# checking is disabled.

dt = efs.DateTime
print(dt.to_s(dt.set_ymd(2024, 2, 29)))  # => 20240229
print(dt.set_ymd(2023, 2, 29, False))  # => 0

# Example datetime_start_of_day
# Preserve the civil date and clear all time fields.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.to_s(dt.start_of_day(stamp)))  # => 20240229

# Example datetime_third_wednesday_of_month
# Move to the third Wednesday of the same month, preserving the time of day.

dt = efs.DateTime
stamp = dt.make(2024, 2, 10, 12, 30)
print(dt.to_s(dt.third_wednesday_of_month(stamp)))  # => 20240221T12:30:00.000

# Example datetime_time
# Return whole milliseconds since midnight without checking the timestamp.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.time(stamp))  # => 45045123

# Example datetime_to_s
# Format midnight as YYYYMMDD and other times with 3, 6 or 9 fractional digits. Use an efs.FORMAT_*
# constant to select a style. Invalid timestamps yield "InvalidDay". With no arguments
# Python returns the module name.

dt = efs.DateTime
stamp = dt.make(2024, 2, 29, 12, 30)
print(dt.to_s(stamp))  # => 20240229T12:30:00.000
print(dt.to_s(stamp, efs.FORMAT_EUROPEAN))  # => 29/02/2024
print(dt.to_s())  # => efs.DateTime

# Example datetime_to_string
# Format just the date. Choose a DateTime.Format_* constant for a different style. Invalid
# timestamps yield "InvalidDay".

dt = efs.DateTime
stamp = dt.make(2024, 2, 29, 12, 30)
print(dt.to_string(stamp))  # => 20240229
print(dt.to_string(stamp, dt.FORMAT_FINNISH))  # => 29.02.2024

# Example datetime_to_yyyymmdd
# Return the year, month and day as one YYYYMMDD integer. The time of day is discarded.

dt = efs.DateTime
stamp = dt.make(2024, 2, 29, 14, 30)
print(dt.to_yyyymmdd(stamp))  # => 20240229

# Example datetime_today
# Read the local civil date at midnight. The date depends on the system clock and local time
# zone.

dt = efs.DateTime
today = dt.today()
print(dt.get(today)[-4:])  # => [0, 0, 0, 0]

# Example datetime_week_day
# Return the Sunday-based weekday number for a valid timestamp.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.week_day(stamp))  # => 5

# Example datetime_weekday
# Return the weekday number, with efs.SUNDAY equal to 1 and efs.SATURDAY equal to 7.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.weekday(stamp))  # => 5

# Example datetime_year
# Return the calendar year.

dt = efs.DateTime
stamp = dt.parse("20240229T12:30:45.123")
print(dt.year(stamp))  # => 2024

# Example datetime_year_offset
# Count complete days before January 1 of the given year, starting at 1900-01-01. Supported
# years run from 1900 to 2258.

dt = efs.DateTime
print(dt.year_offset(1900))  # => 0
print(dt.year_offset(1901))  # => 365

# Generated by bindings/generate_time.py for date examples
# Example datetime_fractional_day_of_year
# Return the one-based civil day with its fraction. Set split to true for [day, nanoseconds
# since midnight].

stamp = efs.DateTime.make(2024, 2, 29, 12)
result = efs.DateTime.fractional_day_of_year(stamp)
print(format(result, ".6f"))  # => 60.500000

# Keep one nanosecond past noon as an integer. Print the ordinal and nanoseconds since midnight.
precise = efs.DateTime.make_ns(2024, 2, 29, 12, 0, 0, 1)
result = efs.DateTime.fractional_day_of_year(precise, True)
print(result[0])  # => 60
print(result[1])  # => 43200000000001

# Example datetime_from_fractional_day_of_year
# Pack a year and an ordinal given as a number or [day, nanoseconds since midnight].

result = efs.DateTime.from_fractional_day_of_year(2024, 60.5)
print(efs.DateTime.to_s(result))  # => 20240229T12:00:00.000

# Restore leap day at one nanosecond past noon from the exact pair.
result = efs.DateTime.from_fractional_day_of_year(2024, [60, 43200000000001])
print(efs.DateTime.to_s(result))  # => 20240229T12:00:00.000000001

# Example datetime_parse_tle_epoch
# Read YYDDD.dddddddd or columns 19 through 32 of a first TLE line into a UTC timestamp. Years
# span 1957 through 2056.

result = efs.DateTime.parse_tle_epoch("00179.78495062")
print(efs.DateTime.to_s(result))  # => 20000627T18:50:19.733568

# Extract the same timestamp directly from the first line of the Vanguard 1 elements.
line = "1 00005U 58002B   00179.78495062  .00000023  00000-0  28098-4 0  4753"
result = efs.DateTime.parse_tle_epoch(line)
print(efs.DateTime.to_s(result))  # => 20000627T18:50:19.733568

# Example datetime_format_tle_epoch
# Round a UTC calendar timestamp to the nearest TLE tick of 864 microseconds.

satellite = efs.DateTime.parse_tle_epoch("00179.78495062")
result = efs.DateTime.format_tle_epoch(satellite)
print(result)  # => 00179.78495062

# Rounding a half tick forward at year end carries the epoch into 2000.
boundary = efs.DateTime.make_ns(1999, 12, 31, 23, 59, 59, 999568000)
result = efs.DateTime.format_tle_epoch(boundary)
print(result)  # => 00001.00000000
# End generated date examples
