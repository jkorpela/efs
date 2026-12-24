# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : datetime.exs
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

if :code.is_loaded(EFS.Native) == false do
  Code.prepend_path(Path.expand("../../build/elixir/ebin", __DIR__))
end

# Example datetime_add_hours
# Shift by a signed number of hours across midnight. Each civil day has 24 hours.

stamp = EFS.DateTime.parse("20240229T23:59:59.999")
IO.puts(EFS.DateTime.to_s(EFS.DateTime.add_hours(stamp, 1)))  # => 20240301T00:59:59.999

# Example datetime_add_microseconds
# Shift by signed microseconds, preserving any remaining nanoseconds.

stamp = EFS.DateTime.parse("20240229T12:30:45.123456789")
IO.puts(EFS.DateTime.to_s(EFS.DateTime.add_microseconds(stamp, 1)))  # => 20240229T12:30:45.123457789

# Example datetime_add_milliseconds
# Shift by a signed number of milliseconds across midnight. Each civil day has 24 hours.

stamp = EFS.DateTime.parse("20240229T23:59:59.999")
IO.puts(EFS.DateTime.to_s(EFS.DateTime.add_milliseconds(stamp, 250)))  # => 20240301T00:00:00.249

# Example datetime_add_minutes
# Shift by a signed number of minutes across midnight. Each civil day has 24 hours.

stamp = EFS.DateTime.parse("20240229T23:59:59.999")
IO.puts(EFS.DateTime.to_s(EFS.DateTime.add_minutes(stamp, 1)))  # => 20240301T00:00:59.999

# Example datetime_add_nanoseconds
# Shift by signed nanoseconds, carrying across midnight.

stamp = EFS.DateTime.parse("20240229T12:30:45.123456789")
IO.puts(EFS.DateTime.to_s(EFS.DateTime.add_nanoseconds(stamp, 1)))  # => 20240229T12:30:45.123456790

# Example datetime_add_seconds
# Shift by a signed number of seconds across midnight. Each civil day has 24 hours.

stamp = EFS.DateTime.parse("20240229T23:59:59.999")
IO.puts(EFS.DateTime.to_s(EFS.DateTime.add_seconds(stamp, 1)))  # => 20240301T00:00:00.999

# Example datetime_big_year
# Expand 0 through 50 into 2000 through 2050 and 51 through 99 into 1951 through 1999.

IO.puts(EFS.DateTime.big_year(50))  # => 2050
IO.puts(EFS.DateTime.big_year(51))  # => 1951

# Example datetime_date
# Parse text or construct midnight from civil fields or an eight-digit integer. A single
# integer at least MIN_DATETIME selects the packed timestamp overload and returns its one-based
# day number. Pass false for check to return zero on invalid fields.

leap_day = EFS.DateTime.date(2024, 2, 29)
IO.puts(EFS.DateTime.date("2024-02-29") == leap_day)  # => true
IO.puts(EFS.DateTime.date(20240229) == leap_day)  # => true
IO.puts(EFS.DateTime.date(leap_day) == EFS.DateTime.day_number(leap_day))  # => true
IO.puts(EFS.DateTime.date(20230229, false))  # => 0

# Example datetime_day
# Return the day of the month starting at one.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.puts(EFS.DateTime.day(stamp))  # => 29

# Example datetime_day_number
# Extract the one-based day count since 1900-01-01 without validating the
# timestamp.

IO.puts(EFS.DateTime.day_number(EFS.DateTime.min_datetime()))  # => 1
IO.puts(EFS.DateTime.day_number(EFS.DateTime.make(1900, 1, 2, 12)))  # => 2

# Example datetime_day_of_month
# Return the one-based calendar day within its month.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.puts(EFS.DateTime.day_of_month(stamp))  # => 29

# Example datetime_day_of_week
# Look up a weekday by the first three letters of its English name. An unknown name returns
# zero.

IO.puts(EFS.DateTime.day_of_week("Thursday") == EFS.thursday())  # => true
IO.puts(EFS.DateTime.day_of_week("xyz"))  # => 0

# Example datetime_day_of_week_name
# Return the English name for a Sunday-based weekday number. An invalid number yields
# "Unknown".

IO.puts(EFS.DateTime.day_of_week_name(EFS.thursday()))  # => Thursday

# Example datetime_day_of_week_name_upper
# Return the uppercase English name for a Sunday-based weekday number. An invalid number yields
# "Unknown".

IO.puts(EFS.DateTime.day_of_week_name_upper(EFS.thursday()))  # => THURSDAY

# Example datetime_day_of_week_short_name
# Return the three-letter English abbreviation for a Sunday-based weekday number. An invalid
# number yields "NaD".

IO.puts(EFS.DateTime.day_of_week_short_name(EFS.thursday()))  # => Thu

# Example datetime_day_of_year
# Return the ordinal day within the year. January 1 is day one.

stamp = EFS.DateTime.date(20240229)
IO.puts(EFS.DateTime.day_of_year(stamp))  # => 60
IO.puts(EFS.DateTime.day_of_year(2023, 2, 28))  # => 59

# Example datetime_days_in_month
# Return the number of days in a month, accounting for leap years. Invalid months raise
# EFS.Error.

stamp = EFS.DateTime.date(20240229)
IO.puts(EFS.DateTime.days_in_month(stamp))  # => 29
IO.puts(EFS.DateTime.days_in_month(2023, 2))  # => 28

# Example datetime_easter_monday
# Return the one-based day of the year for Easter Monday. Calendar years outside 1900 through
# 2099 raise EFS.Error.

ordinal = EFS.DateTime.easter_monday(2024)
IO.puts(ordinal)  # => 92
IO.puts(EFS.DateTime.to_s(EFS.DateTime.add_days(EFS.DateTime.date(20240101), ordinal - 1)))  # => 20240401

# Example datetime_first_date_in_month
# Move to the first calendar day of the same month, preserving the time of day.

stamp = EFS.DateTime.make(2024, 2, 10, 12, 30)
IO.puts(EFS.DateTime.to_s(EFS.DateTime.first_date_in_month(stamp)))  # => 20240201T12:30:00.000

# Example datetime_from_string
# Parse a date or timestamp using the same rules as parse. A missing time means midnight.

IO.inspect(EFS.DateTime.get(EFS.DateTime.from_string("29-Feb-2024")), charlists: :as_lists)  # => [2024, 2, 29, 0, 0, 0, 0]

# Example datetime_from_yyyymmdd
# Convert a decimal YYYYMMDD integer to a packed timestamp at midnight. Invalid dates raise
# EFS.Error when checked and return zero otherwise.

IO.puts(EFS.DateTime.to_s(EFS.DateTime.from_yyyymmdd(20240229)))  # => 20240229
IO.puts(EFS.DateTime.from_yyyymmdd(20230229, false))  # => 0

# Example datetime_get
# Return year, month, day, hour, minute, second and millisecond in order. Choose 3 for just the
# civil date or 7 for all fields. Other field counts raise ArgumentError.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.inspect(EFS.DateTime.get(stamp), charlists: :as_lists)  # => [2024, 2, 29, 12, 30, 45, 123]
IO.inspect(EFS.DateTime.get(stamp, 3), charlists: :as_lists)  # => [2024, 2, 29]

# Example datetime_get_ns
# Return year, month, day, hour, minute, second and nanosecond in order.

stamp = EFS.DateTime.parse("20240229T12:30:45.123456789")
IO.inspect(EFS.DateTime.get_ns(stamp), charlists: :as_lists)  # => [2024, 2, 29, 12, 30, 45, 123456789]

# Example datetime_get_ymd
# Return the calendar year, month and day, ignoring any time fields.

stamp = EFS.DateTime.make(2024, 2, 29, 17, 30)
IO.inspect(EFS.DateTime.get_ymd(stamp), charlists: :as_lists)  # => [2024, 2, 29]

# Example datetime_gregorian_days_before_year
# Count complete days before January 1 of the given year, starting at 1900-01-01. Supported
# years run from 1900 to 2258.

IO.puts(EFS.DateTime.Gregorian.days_before_year(1900))  # => 0
IO.puts(EFS.DateTime.Gregorian.days_before_year(1901))  # => 365

# Example datetime_gregorian_decode_unchecked
# Extract the year, month, day and one-based day of year. Elixir validates the timestamp before
# calling the unchecked C++ helper.

stamp = EFS.DateTime.date(20240229)
IO.inspect(EFS.DateTime.Gregorian.decode_unchecked(stamp), charlists: :as_lists)  # => [2024, 2, 29, 60]

# Example datetime_gregorian_encode_yyyymmdd
# Convert a decoded list of year, month, day and ordinal to a decimal YYYYMMDD integer. The
# date comes from the first three fields.

fields = [2024, 2, 29, 60]
IO.puts(EFS.DateTime.Gregorian.encode_yyyymmdd(fields))  # => 20240229

# Example datetime_gregorian_leap
# Apply the Gregorian divisibility rules to a year.

IO.puts(EFS.DateTime.Gregorian.leap(2000))  # => true
IO.puts(EFS.DateTime.Gregorian.leap(2100))  # => false

# Example datetime_gregorian_midnight
# Pack a valid date at midnight. The Elixir binding checks the fields before invoking the
# native helper.

stamp = EFS.DateTime.Gregorian.midnight(2024, 2, 29)
IO.puts(EFS.DateTime.to_s(stamp))  # => 20240229

# Example datetime_gregorian_month_length
# Return the length of a month from 1 through 12 given the leap-year flag.

IO.puts(EFS.DateTime.Gregorian.month_length(2, true))  # => 29
IO.puts(EFS.DateTime.Gregorian.month_length(2, false))  # => 28

# Example datetime_gregorian_month_start
# Count complete days from January 1 to the start of a month from 1 through 12.

IO.puts(EFS.DateTime.Gregorian.month_start(3, true))  # => 60
IO.puts(EFS.DateTime.Gregorian.month_start(3, false))  # => 59

# Example datetime_gregorian_require_valid
# Return nil for a valid timestamp. An invalid packed value raises EFS.Error.

IO.inspect(EFS.DateTime.Gregorian.require_valid(EFS.DateTime.date(20240229)), charlists: :as_lists)  # => nil
try do
  EFS.DateTime.Gregorian.require_valid(EFS.DateTime.invalid_datetime())
rescue
  error in EFS.Error ->
    IO.puts(inspect(error.__struct__))  # => EFS.Error
end

# Example datetime_gregorian_shift_days
# Shift by whole days while preserving time. Return zero if the input or result is outside the
# timestamp range.

start = EFS.DateTime.make(2024, 3, 1, 12)
IO.puts(EFS.DateTime.to_s(EFS.DateTime.Gregorian.shift_days(start, -1)))  # => 20240229T12:00:00.000
IO.puts(EFS.DateTime.Gregorian.shift_days(EFS.DateTime.min_datetime(), -1))  # => 0

# Example datetime_gregorian_shift_months
# Shift by months, clamping the day to month end. Return the timestamp and the zero-based month
# index since January of year zero. Failure returns [0, -1].

[stamp, index] = EFS.DateTime.Gregorian.shift_months(EFS.DateTime.date(20240131), 1)
IO.puts(EFS.DateTime.to_s(stamp))  # => 20240229
IO.puts(index)  # => 24289
IO.inspect(EFS.DateTime.Gregorian.shift_months(EFS.DateTime.min_datetime(), -1), charlists: :as_lists)  # => [0, -1]

# Example datetime_gregorian_try_midnight
# Pack a date at midnight or return EFS.DateTime.invalid_datetime() for invalid fields.

IO.puts(EFS.DateTime.Gregorian.try_midnight(2024, 2, 29) == EFS.DateTime.date(20240229))  # => true
IO.puts(EFS.DateTime.Gregorian.try_midnight(2023, 2, 29))  # => 0

# Example datetime_gregorian_valid_timestamp
# Check both the supported day range and the nanoseconds since midnight.

IO.puts(EFS.DateTime.Gregorian.valid_timestamp(EFS.DateTime.date(20240229)))  # => true
IO.puts(EFS.DateTime.Gregorian.valid_timestamp(EFS.DateTime.invalid_datetime()))  # => false

# Example datetime_gregorian_weekday_unchecked
# Extract the weekday number with Sunday equal to one. Elixir validates the timestamp before
# calling the unchecked C++ helper.

stamp = EFS.DateTime.date(20240229)
IO.puts(EFS.DateTime.Gregorian.weekday_unchecked(stamp))  # => 5

# Example datetime_gregorian_year_unchecked
# Extract the calendar year. Elixir validates the timestamp before calling the unchecked C++
# helper.

stamp = EFS.DateTime.date(20240229)
IO.puts(EFS.DateTime.Gregorian.year_unchecked(stamp))  # => 2024

# Example datetime_hour
# Return the hour on the 24-hour clock.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.puts(EFS.DateTime.hour(stamp))  # => 12

# Example datetime_is_day_in_month
# Check whether a day exists in the given month and year.

IO.puts(EFS.DateTime.is_day_in_month(2024, 2, 29))  # => true
IO.puts(EFS.DateTime.is_day_in_month(2023, 2, 29))  # => false

# Example datetime_is_end_of_february
# Check whether the day is the final day of February for that year.

IO.puts(EFS.DateTime.is_end_of_february(2024, 2, 28))  # => false
IO.puts(EFS.DateTime.is_end_of_february(2024, 2, 29))  # => true

# Example datetime_is_leap_year
# Apply the Gregorian leap-year rule, including the century exception.

IO.puts(EFS.DateTime.is_leap_year(1900))  # => false
IO.puts(EFS.DateTime.is_leap_year(2000))  # => true

# Example datetime_is_valid_date
# Check the year, month and day or validate a packed timestamp including its time fields.

stamp = EFS.DateTime.date(20240229)
IO.puts(EFS.DateTime.is_valid_date(stamp))  # => true
IO.puts(EFS.DateTime.is_valid_date(2023, 2, 29))  # => false

# Example datetime_is_week_day
# Check for Monday through Friday.

july_fourth = EFS.DateTime.date(20240704)
IO.puts(EFS.DateTime.is_week_day(july_fourth))  # => true

# Example datetime_is_weekend
# Check whether the date falls on Saturday or Sunday.

IO.puts(EFS.DateTime.is_weekend(EFS.DateTime.date(20240601)))  # => true

# Example datetime_last_date_in_month
# Move to the last calendar day of the same month, preserving the time of day.

stamp = EFS.DateTime.make(2024, 2, 10, 12, 30)
IO.puts(EFS.DateTime.to_s(EFS.DateTime.last_date_in_month(stamp)))  # => 20240229T12:30:00.000

# Example datetime_little_year
# Reduce years 1951 through 2050 to two digits. Other years pass through unchanged.

IO.puts(EFS.DateTime.little_year(2024))  # => 24
IO.puts(EFS.DateTime.little_year(2051))  # => 2051

# Example datetime_make
# Build a packed timestamp. Hours run from 0 to 23 and milliseconds from 0 to 999. Invalid
# fields raise EFS.Error unless check is false, which returns zero. The text form uses parse.

stamp = EFS.DateTime.make(2024, 2, 29, 12, 30, 45, 123)
IO.puts(EFS.DateTime.to_s(stamp))  # => 20240229T12:30:45.123
IO.inspect(EFS.DateTime.get_ymd(EFS.DateTime.make("29-Feb-2024")), charlists: :as_lists)  # => [2024, 2, 29]
IO.puts(EFS.DateTime.make(2023, 2, 29, 0, 0, 0, 0, false))  # => 0

# Example datetime_make_ns
# Build a timestamp with a fractional second from 0 to 999,999,999 nanoseconds.

IO.puts(EFS.DateTime.to_s(EFS.DateTime.make_ns(2024, 2, 29, 12, 30, 45, 123456789)))  # => 20240229T12:30:45.123456789

# Example datetime_microsecond
# Return whole microseconds within the second, from 0 to 999,999.

stamp = EFS.DateTime.parse("20240229T12:30:45.123456789")
IO.puts(EFS.DateTime.microsecond(stamp))  # => 123456

# Example datetime_millisecond
# Return the millisecond within the current second.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.puts(EFS.DateTime.millisecond(stamp))  # => 123

# Example datetime_minute
# Return the minute within the current hour.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.puts(EFS.DateTime.minute(stamp))  # => 30

# Example datetime_month
# Return the month number, from 1 through 12.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.puts(EFS.DateTime.month(stamp))  # => 2

# Example datetime_month_length
# Return the length of a month from 1 through 12 given the leap-year flag.

IO.puts(EFS.DateTime.month_length(2, true))  # => 29
IO.puts(EFS.DateTime.month_length(2, false))  # => 28

# Example datetime_month_offset
# Count complete days from January 1 to the start of a month from 1 through 12.

IO.puts(EFS.DateTime.month_offset(3, true))  # => 60
IO.puts(EFS.DateTime.month_offset(3, false))  # => 59

# Example datetime_nanosecond
# Return nanoseconds within the second, from 0 to 999,999,999.

stamp = EFS.DateTime.parse("20240229T12:30:45.123456789")
IO.puts(EFS.DateTime.nanosecond(stamp))  # => 123456789

# Example datetime_non_leap_days
# Count days in a forward interval, skipping any February 29 after the start through the end
# date.

IO.puts(EFS.DateTime.non_leap_days(EFS.DateTime.date(20240228), EFS.DateTime.date(20240301)))  # => 1

# Example datetime_now
# Read local date and time at system clock resolution. Packed timestamps do not store a time
# zone.

now = EFS.DateTime.now()
IO.puts(EFS.DateTime.is_valid_date(now))  # => true
IO.puts(length(EFS.DateTime.get(now)))  # => 7

# Example datetime_parse
# Parse a compact or hyphenated date, a named month, a numeric date with slashes or dots, or a
# timestamp with 3, 6 or 9 fractional digits. Ambiguous slash dates use the month first. Invalid input raises
# EFS.Error.

IO.inspect(EFS.DateTime.get(EFS.DateTime.parse("20240229T12:30:45.123")), charlists: :as_lists)  # => [2024, 2, 29, 12, 30, 45, 123]
IO.inspect(EFS.DateTime.get_ymd(EFS.DateTime.parse("03/04/2024")), charlists: :as_lists)  # => [2024, 3, 4]

# Example datetime_second
# Return the whole second within the current minute.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.puts(EFS.DateTime.second(stamp))  # => 45

# Example datetime_set_ymd
# Construct midnight from civil fields. Invalid dates raise EFS.Error or return zero when
# checking is disabled.

IO.puts(EFS.DateTime.to_s(EFS.DateTime.set_ymd(2024, 2, 29)))  # => 20240229
IO.puts(EFS.DateTime.set_ymd(2023, 2, 29, false))  # => 0

# Example datetime_start_of_day
# Preserve the civil date and clear all time fields.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.puts(EFS.DateTime.to_s(EFS.DateTime.start_of_day(stamp)))  # => 20240229

# Example datetime_third_wednesday_of_month
# Move to the third Wednesday of the same month, preserving the time of day.

stamp = EFS.DateTime.make(2024, 2, 10, 12, 30)
IO.puts(EFS.DateTime.to_s(EFS.DateTime.third_wednesday_of_month(stamp)))  # => 20240221T12:30:00.000

# Example datetime_time
# Return whole milliseconds since midnight without checking the timestamp.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.puts(EFS.DateTime.time(stamp))  # => 45045123

# Example datetime_to_s
# Format midnight as YYYYMMDD and other times with 3, 6 or 9 fractional digits. Use EFS.format_european() to
# select a style. Invalid timestamps yield "InvalidDay". With no arguments Elixir returns the
# module name.

stamp = EFS.DateTime.make(2024, 2, 29, 12, 30)
IO.puts(EFS.DateTime.to_s(stamp))  # => 20240229T12:30:00.000
IO.puts(EFS.DateTime.to_s(stamp, EFS.format_european()))  # => 29/02/2024
IO.puts(EFS.DateTime.to_s())  # => EFS.DateTime

# Example datetime_to_string
# Format just the date. Pass EFS.DateTime.format_finnish() for a different style. Invalid
# timestamps yield "InvalidDay".

stamp = EFS.DateTime.make(2024, 2, 29, 12, 30)
IO.puts(EFS.DateTime.to_string(stamp))  # => 20240229
IO.puts(EFS.DateTime.to_string(stamp, EFS.DateTime.format_finnish()))  # => 29.02.2024

# Example datetime_to_yyyymmdd
# Return the year, month and day as one YYYYMMDD integer. The time of day is discarded.

stamp = EFS.DateTime.make(2024, 2, 29, 14, 30)
IO.puts(EFS.DateTime.to_yyyymmdd(stamp))  # => 20240229

# Example datetime_today
# Read the local civil date at midnight. The date depends on the system clock and local time
# zone.

today = EFS.DateTime.today()
IO.inspect(Enum.take(EFS.DateTime.get(today), -4), charlists: :as_lists)  # => [0, 0, 0, 0]

# Example datetime_week_day
# Return the Sunday-based weekday number for a valid timestamp.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.puts(EFS.DateTime.week_day(stamp))  # => 5

# Example datetime_weekday
# Return the weekday number, with EFS.sunday() equal to 1 and EFS.saturday() equal to 7.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.puts(EFS.DateTime.weekday(stamp))  # => 5

# Example datetime_year
# Return the calendar year.

stamp = EFS.DateTime.parse("20240229T12:30:45.123")
IO.puts(EFS.DateTime.year(stamp))  # => 2024

# Example datetime_year_offset
# Count complete days before January 1 of the given year, starting at 1900-01-01. Supported
# years run from 1900 to 2258.

IO.puts(EFS.DateTime.year_offset(1900))  # => 0
IO.puts(EFS.DateTime.year_offset(1901))  # => 365

# Generated by bindings/generate_time.py for date examples
# Example datetime_fractional_day_of_year
# Return the one-based civil day with its fraction. Set split to true for [day, nanoseconds
# since midnight].

stamp = EFS.DateTime.make(2024, 2, 29, 12)
result = EFS.DateTime.fractional_day_of_year(stamp)
IO.puts(:erlang.float_to_binary(result, decimals: 6))  # => 60.500000

# Keep one nanosecond past noon as an integer. Print the ordinal and nanoseconds since midnight.
precise = EFS.DateTime.make_ns(2024, 2, 29, 12, 0, 0, 1)
result = EFS.DateTime.fractional_day_of_year(precise, true)
IO.puts(Enum.at(result, 0))  # => 60
IO.puts(Enum.at(result, 1))  # => 43200000000001

# Example datetime_from_fractional_day_of_year
# Pack a year and an ordinal given as a number or [day, nanoseconds since midnight].

result = EFS.DateTime.from_fractional_day_of_year(2024, 60.5)
IO.puts(EFS.DateTime.to_s(result))  # => 20240229T12:00:00.000

# Restore leap day at one nanosecond past noon from the exact pair.
result = EFS.DateTime.from_fractional_day_of_year(2024, [60, 43200000000001])
IO.puts(EFS.DateTime.to_s(result))  # => 20240229T12:00:00.000000001

# Example datetime_parse_tle_epoch
# Read YYDDD.dddddddd or columns 19 through 32 of a first TLE line into a UTC timestamp. Years
# span 1957 through 2056.

result = EFS.DateTime.parse_tle_epoch("00179.78495062")
IO.puts(EFS.DateTime.to_s(result))  # => 20000627T18:50:19.733568

# Extract the same timestamp directly from the first line of the Vanguard 1 elements.
line = "1 00005U 58002B   00179.78495062  .00000023  00000-0  28098-4 0  4753"
result = EFS.DateTime.parse_tle_epoch(line)
IO.puts(EFS.DateTime.to_s(result))  # => 20000627T18:50:19.733568

# Example datetime_format_tle_epoch
# Round a UTC calendar timestamp to the nearest TLE tick of 864 microseconds.

satellite = EFS.DateTime.parse_tle_epoch("00179.78495062")
result = EFS.DateTime.format_tle_epoch(satellite)
IO.puts(result)  # => 00179.78495062

# Rounding a half tick forward at year end carries the epoch into 2000.
boundary = EFS.DateTime.make_ns(1999, 12, 31, 23, 59, 59, 999568000)
result = EFS.DateTime.format_tle_epoch(boundary)
IO.puts(result)  # => 00001.00000000
# End generated date examples
