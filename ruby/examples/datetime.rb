###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : datetime.rb
# Date    : 12/22/2026
# Author  : Juha Korpela
#
# SPDX-License-Identifier: MIT
#
###############################################################################
#
# This software is licensed under the MIT License. Permission is granted to
# use, copy, modify, merge, publish, distribute, sublicense, and sell copies
# of this software, subject to the terms and conditions of the MIT License.
# All copies or substantial portions of this software must retain the
# copyright and permission notices. For the full license text, see the
# accompanying LICENSE file or visit https://opensource.org/license/mit.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
#
###############################################################################

require "efs"

# Example datetime_add_hours
# call-seq:
#   EFS::DateTime.add_hours(stamp, hours) -> Integer
#
# Shift by a signed number of hours across midnight. Each civil day has 24 hours.

dt = EFS::DateTime
stamp = dt.parse("20240229T23:59:59.999")
p dt.to_s(dt.add_hours(stamp, 1)) # => "20240301T00:59:59.999"

# Example datetime_add_microseconds
# call-seq:
#   EFS::DateTime.add_microseconds(stamp, microseconds) -> Integer
#
# Shift by signed microseconds, preserving any remaining nanoseconds.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123456789")
puts dt.to_s(dt.add_microseconds(stamp, 1)) # => 20240229T12:30:45.123457789

# Example datetime_add_milliseconds
# call-seq:
#   EFS::DateTime.add_milliseconds(stamp, milliseconds) -> Integer
#
# Shift by a signed number of milliseconds across midnight. Each civil day has 24 hours.

dt = EFS::DateTime
stamp = dt.parse("20240229T23:59:59.999")
p dt.to_s(dt.add_milliseconds(stamp, 250)) # => "20240301T00:00:00.249"

# Example datetime_add_minutes
# call-seq:
#   EFS::DateTime.add_minutes(stamp, minutes) -> Integer
#
# Shift by a signed number of minutes across midnight. Each civil day has 24 hours.

dt = EFS::DateTime
stamp = dt.parse("20240229T23:59:59.999")
p dt.to_s(dt.add_minutes(stamp, 1)) # => "20240301T00:00:59.999"

# Example datetime_add_nanoseconds
# call-seq:
#   EFS::DateTime.add_nanoseconds(stamp, nanoseconds) -> Integer
#
# Shift by signed nanoseconds, carrying across midnight.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123456789")
puts dt.to_s(dt.add_nanoseconds(stamp, 1)) # => 20240229T12:30:45.123456790

# Example datetime_add_seconds
# call-seq:
#   EFS::DateTime.add_seconds(stamp, seconds) -> Integer
#
# Shift by a signed number of seconds across midnight. Each civil day has 24 hours.

dt = EFS::DateTime
stamp = dt.parse("20240229T23:59:59.999")
p dt.to_s(dt.add_seconds(stamp, 1)) # => "20240301T00:00:00.999"

# Example datetime_big_year
# call-seq:
#   EFS::DateTime.big_year(year) -> Integer
#
# Expand 0 through 50 into 2000 through 2050 and 51 through 99 into 1951 through 1999.

dt = EFS::DateTime
p dt.big_year(50) # => 2050
p dt.big_year(51) # => 1951

# Example datetime_date
# call-seq:
#   EFS::DateTime.date(text) -> Integer
#   EFS::DateTime.date(year, month, day, check = true) -> Integer
#   EFS::DateTime.date(yyyymmdd, check = true) -> Integer
#   EFS::DateTime.date(stamp) -> Integer
#
# Parse text or construct midnight from civil fields or an eight-digit integer. A single
# integer at least MIN_DATETIME selects the packed timestamp overload and returns its
# one-based day number. Pass false for check to return zero on invalid fields.

dt = EFS::DateTime
leap_day = dt.date(2024, 2, 29)
p dt.date("2024-02-29") == leap_day # => true
p dt.date(20240229) == leap_day # => true
p dt.date(leap_day) == dt.day_number(leap_day) # => true
p dt.date(20230229, false) # => 0

# Example datetime_day
# call-seq:
#   EFS::DateTime.day(stamp) -> Integer
#
# Return the day of the month starting at one.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.day(stamp) # => 29

# Example datetime_day_number
# call-seq:
#   EFS::DateTime.day_number(stamp) -> Integer
#
# Extract the one-based day count since 1900-01-01 without validating the
# timestamp.

dt = EFS::DateTime
p dt.day_number(dt::MIN_DATETIME) # => 1
p dt.day_number(dt.make(1900, 1, 2, 12)) # => 2

# Example datetime_day_of_month
# call-seq:
#   EFS::DateTime.day_of_month(stamp) -> Integer
#
# Return the one-based calendar day within its month.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.day_of_month(stamp) # => 29

# Example datetime_day_of_week
# call-seq:
#   EFS::DateTime.day_of_week(text) -> Integer
#
# Look up a weekday by the first three letters of its English name. An unknown name
# returns zero.

dt = EFS::DateTime
p dt.day_of_week("Thursday") == EFS::THURSDAY # => true
p dt.day_of_week("xyz") # => 0

# Example datetime_day_of_week_name
# call-seq:
#   EFS::DateTime.day_of_week_name(weekday) -> String
#
# Return the English name for a Sunday-based weekday number. An invalid number yields
# "Unknown".

dt = EFS::DateTime
p dt.day_of_week_name(EFS::THURSDAY) # => "Thursday"

# Example datetime_day_of_week_name_upper
# call-seq:
#   EFS::DateTime.day_of_week_name_upper(weekday) -> String
#
# Return the uppercase English name for a Sunday-based weekday number. An invalid number
# yields "Unknown".

dt = EFS::DateTime
p dt.day_of_week_name_upper(EFS::THURSDAY) # => "THURSDAY"

# Example datetime_day_of_week_short_name
# call-seq:
#   EFS::DateTime.day_of_week_short_name(weekday) -> String
#
# Return the three-letter English abbreviation for a Sunday-based weekday number. An
# invalid number yields "NaD".

dt = EFS::DateTime
p dt.day_of_week_short_name(EFS::THURSDAY) # => "Thu"

# Example datetime_day_of_year
# call-seq:
#   EFS::DateTime.day_of_year(stamp) -> Integer
#   EFS::DateTime.day_of_year(year, month, day) -> Integer
#
# Return the ordinal day within the year. January 1 is day one.

dt = EFS::DateTime
stamp = dt.date(20240229)
p dt.day_of_year(stamp) # => 60
p dt.day_of_year(2023, 2, 28) # => 59

# Example datetime_days_in_month
# call-seq:
#   EFS::DateTime.days_in_month(stamp) -> Integer
#   EFS::DateTime.days_in_month(year, month) -> Integer
#
# Return the number of days in a month, accounting for leap years. Invalid months raise
# EFS::Error.

dt = EFS::DateTime
stamp = dt.date(20240229)
p dt.days_in_month(stamp) # => 29
p dt.days_in_month(2023, 2) # => 28

# Example datetime_easter_monday
# call-seq:
#   EFS::DateTime.easter_monday(year) -> Integer
#
# Return the one-based day of the year for Easter Monday. Calendar years outside 1900
# through 2099 raise EFS::Error.

dt = EFS::DateTime
ordinal = dt.easter_monday(2024)
p ordinal # => 92
p dt.to_s(dt.add_days(dt.date(20240101), ordinal - 1)) # => "20240401"

# Example datetime_first_date_in_month
# call-seq:
#   EFS::DateTime.first_date_in_month(stamp) -> Integer
#
# Move to the first calendar day of the same month, preserving the time of day.

dt = EFS::DateTime
stamp = dt.make(2024, 2, 10, 12, 30)
p dt.to_s(dt.first_date_in_month(stamp)) # => "20240201T12:30:00.000"

# Example datetime_from_string
# call-seq:
#   EFS::DateTime.from_string(text) -> Integer
#
# Parse a date or timestamp using the same rules as parse. A missing time means midnight.

dt = EFS::DateTime
p dt.get(dt.from_string("29-Feb-2024")) # => [2024, 2, 29, 0, 0, 0, 0]

# Example datetime_from_yyyymmdd
# call-seq:
#   EFS::DateTime.from_yyyymmdd(yyyymmdd, check = true) -> Integer
#
# Convert a decimal YYYYMMDD integer to a packed timestamp at midnight. Invalid dates
# raise EFS::Error when checked and return zero otherwise.

dt = EFS::DateTime
p dt.to_s(dt.from_yyyymmdd(20240229)) # => "20240229"
p dt.from_yyyymmdd(20230229, false) # => 0

# Example datetime_get
# call-seq:
#   EFS::DateTime.get(stamp) -> Array
#   EFS::DateTime.get(stamp, fields) -> Array
#
# Return year, month, day, hour, minute, second and millisecond in order. Choose 3 for
# just the civil date or 7 for all fields. Other field counts raise ArgumentError.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.get(stamp) # => [2024, 2, 29, 12, 30, 45, 123]
p dt.get(stamp, 3) # => [2024, 2, 29]

# Example datetime_get_ns
# call-seq:
#   EFS::DateTime.get_ns(stamp) -> Array
#
# Return year, month, day, hour, minute, second and nanosecond in order.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123456789")
p dt.get_ns(stamp) # => [2024, 2, 29, 12, 30, 45, 123456789]

# Example datetime_get_ymd
# call-seq:
#   EFS::DateTime.get_ymd(stamp) -> Array
#
# Return the calendar year, month and day, ignoring any time fields.

dt = EFS::DateTime
stamp = dt.make(2024, 2, 29, 17, 30)
p dt.get_ymd(stamp) # => [2024, 2, 29]

# Example datetime_gregorian_days_before_year
# call-seq:
#   EFS::DateTime::Gregorian.days_before_year(year) -> Integer
#
# Count complete days before January 1 of the given year, starting at 1900-01-01.
# Supported years run from 1900 to 2258.

g = EFS::DateTime::Gregorian
p g.days_before_year(1900) # => 0
p g.days_before_year(1901) # => 365

# Example datetime_gregorian_decode_unchecked
# call-seq:
#   EFS::DateTime::Gregorian.decode_unchecked(stamp) -> Array
#
# Extract the year, month, day and one-based day of year. Ruby validates the timestamp
# before calling the unchecked C++ helper.

dt = EFS::DateTime
g = EFS::DateTime::Gregorian
stamp = dt.date(20240229)
p g.decode_unchecked(stamp) # => [2024, 2, 29, 60]

# Example datetime_gregorian_encode_yyyymmdd
# call-seq:
#   EFS::DateTime::Gregorian.encode_yyyymmdd(fields) -> Integer
#
# Convert a decoded array of year, month, day and ordinal to a decimal YYYYMMDD integer.
# The date comes from the first three fields.

g = EFS::DateTime::Gregorian
fields = [2024, 2, 29, 60]
p g.encode_yyyymmdd(fields) # => 20240229

# Example datetime_gregorian_leap
# call-seq:
#   EFS::DateTime::Gregorian.leap(year) -> true or false
#
# Apply the Gregorian divisibility rules to a year.

g = EFS::DateTime::Gregorian
p g.leap(2000) # => true
p g.leap(2100) # => false

# Example datetime_gregorian_midnight
# call-seq:
#   EFS::DateTime::Gregorian.midnight(year, month, day) -> Integer
#
# Pack a valid date at midnight. The Ruby binding checks the fields before invoking the
# native helper.

dt = EFS::DateTime
g = EFS::DateTime::Gregorian
stamp = g.midnight(2024, 2, 29)
p dt.to_s(stamp) # => "20240229"

# Example datetime_gregorian_month_length
# call-seq:
#   EFS::DateTime::Gregorian.month_length(month, leap) -> Integer
#
# Return the length of a month from 1 through 12 given the leap-year flag.

g = EFS::DateTime::Gregorian
p g.month_length(2, true) # => 29
p g.month_length(2, false) # => 28

# Example datetime_gregorian_month_start
# call-seq:
#   EFS::DateTime::Gregorian.month_start(month, leap) -> Integer
#
# Count complete days from January 1 to the start of a month from 1 through 12.

g = EFS::DateTime::Gregorian
p g.month_start(3, true) # => 60
p g.month_start(3, false) # => 59

# Example datetime_gregorian_require_valid
# call-seq:
#   EFS::DateTime::Gregorian.require_valid(stamp) -> nil
#
# Return nil for a valid timestamp. An invalid packed value raises EFS::Error.

dt = EFS::DateTime
g = EFS::DateTime::Gregorian
p g.require_valid(dt.date(20240229)) # => nil
begin
  g.require_valid(dt::INVALID_DATETIME)
rescue EFS::Error => error
  p error.class # => EFS::Error
end

# Example datetime_gregorian_shift_days
# call-seq:
#   EFS::DateTime::Gregorian.shift_days(stamp, days) -> Integer
#
# Shift by whole days while preserving time. Return zero if the input or result is
# outside the timestamp range.

dt = EFS::DateTime
g = EFS::DateTime::Gregorian
start = dt.make(2024, 3, 1, 12)
p dt.to_s(g.shift_days(start, -1)) # => "20240229T12:00:00.000"
p g.shift_days(dt::MIN_DATETIME, -1) # => 0

# Example datetime_gregorian_shift_months
# call-seq:
#   EFS::DateTime::Gregorian.shift_months(stamp, months) -> Array
#
# Shift by months, clamping the day to month end. Return the timestamp and the zero-based
# month index since January of year zero. Failure returns [0, -1].

dt = EFS::DateTime
g = EFS::DateTime::Gregorian
stamp, index = g.shift_months(dt.date(20240131), 1)
p dt.to_s(stamp) # => "20240229"
p index # => 24289
p g.shift_months(dt::MIN_DATETIME, -1) # => [0, -1]

# Example datetime_gregorian_try_midnight
# call-seq:
#   EFS::DateTime::Gregorian.try_midnight(year, month, day) -> Integer
#
# Pack a date at midnight or return INVALID_DATETIME for invalid fields.

dt = EFS::DateTime
g = EFS::DateTime::Gregorian
p g.try_midnight(2024, 2, 29) == dt.date(20240229) # => true
p g.try_midnight(2023, 2, 29) # => 0

# Example datetime_gregorian_valid_timestamp
# call-seq:
#   EFS::DateTime::Gregorian.valid_timestamp(stamp) -> true or false
#
# Check both the supported day range and the nanoseconds since midnight.

dt = EFS::DateTime
g = EFS::DateTime::Gregorian
p g.valid_timestamp(dt.date(20240229)) # => true
p g.valid_timestamp(dt::INVALID_DATETIME) # => false

# Example datetime_gregorian_weekday_unchecked
# call-seq:
#   EFS::DateTime::Gregorian.weekday_unchecked(stamp) -> Integer
#
# Extract the weekday number with Sunday equal to one. Ruby validates the timestamp
# before calling the unchecked C++ helper.

dt = EFS::DateTime
g = EFS::DateTime::Gregorian
stamp = dt.date(20240229)
p g.weekday_unchecked(stamp) # => 5

# Example datetime_gregorian_year_unchecked
# call-seq:
#   EFS::DateTime::Gregorian.year_unchecked(stamp) -> Integer
#
# Extract the calendar year. Ruby validates the timestamp before calling the unchecked
# C++ helper.

dt = EFS::DateTime
g = EFS::DateTime::Gregorian
stamp = dt.date(20240229)
p g.year_unchecked(stamp) # => 2024

# Example datetime_hour
# call-seq:
#   EFS::DateTime.hour(stamp) -> Integer
#
# Return the hour on the 24-hour clock.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.hour(stamp) # => 12

# Example datetime_is_day_in_month
# call-seq:
#   EFS::DateTime.is_day_in_month(year, month, day) -> true or false
#
# Check whether a day exists in the given month and year.

dt = EFS::DateTime
p dt.is_day_in_month(2024, 2, 29) # => true
p dt.is_day_in_month(2023, 2, 29) # => false

# Example datetime_is_end_of_february
# call-seq:
#   EFS::DateTime.is_end_of_february(year, month, day) -> true or false
#
# Check whether the day is the final day of February for that year.

dt = EFS::DateTime
p dt.is_end_of_february(2024, 2, 28) # => false
p dt.is_end_of_february(2024, 2, 29) # => true

# Example datetime_is_leap_year
# call-seq:
#   EFS::DateTime.is_leap_year(year) -> true or false
#
# Apply the Gregorian leap-year rule, including the century exception.

dt = EFS::DateTime
p dt.is_leap_year(1900) # => false
p dt.is_leap_year(2000) # => true

# Example datetime_is_valid_date
# call-seq:
#   EFS::DateTime.is_valid_date(stamp) -> true or false
#   EFS::DateTime.is_valid_date(year, month, day) -> true or false
#
# Check the year, month and day or validate a packed timestamp including its time fields.

dt = EFS::DateTime
stamp = dt.date(20240229)
p dt.is_valid_date(stamp) # => true
p dt.is_valid_date(2023, 2, 29) # => false

# Example datetime_is_week_day
# call-seq:
#   EFS::DateTime.is_week_day(stamp) -> true or false
#
# Check for Monday through Friday.

dt = EFS::DateTime
july_fourth = dt.date(20240704)
p dt.is_week_day(july_fourth) # => true

# Example datetime_is_weekend
# call-seq:
#   EFS::DateTime.is_weekend(stamp) -> true or false
#
# Check whether the date falls on Saturday or Sunday.

dt = EFS::DateTime
p dt.is_weekend(dt.date(20240601)) # => true

# Example datetime_last_date_in_month
# call-seq:
#   EFS::DateTime.last_date_in_month(stamp) -> Integer
#
# Move to the last calendar day of the same month, preserving the time of day.

dt = EFS::DateTime
stamp = dt.make(2024, 2, 10, 12, 30)
p dt.to_s(dt.last_date_in_month(stamp)) # => "20240229T12:30:00.000"

# Example datetime_little_year
# call-seq:
#   EFS::DateTime.little_year(year) -> Integer
#
# Reduce years 1951 through 2050 to two digits. Other years pass through unchanged.

dt = EFS::DateTime
p dt.little_year(2024) # => 24
p dt.little_year(2051) # => 2051

# Example datetime_make
# call-seq:
#   EFS::DateTime.make(year, month, day, hour = 0, minute = 0, second = 0, millisecond = 0, check = true) -> Integer
#   EFS::DateTime.make(text) -> Integer
#
# Build a packed timestamp. Hours run from 0 to 23 and milliseconds from 0 to 999.
# Invalid fields raise EFS::Error unless check is false, which returns zero. The text
# form uses parse.

dt = EFS::DateTime
stamp = dt.make(2024, 2, 29, 12, 30, 45, 123)
p dt.to_s(stamp) # => "20240229T12:30:45.123"
p dt.get_ymd(dt.make("29-Feb-2024")) # => [2024, 2, 29]
p dt.make(2023, 2, 29, 0, 0, 0, 0, false) # => 0

# Example datetime_make_ns
# call-seq:
#   EFS::DateTime.make_ns(year, month, day, hour, minute, second, nanosecond) -> Integer
#
# Build a timestamp with a fractional second from 0 to 999,999,999 nanoseconds.

dt = EFS::DateTime
puts dt.to_s(dt.make_ns(2024, 2, 29, 12, 30, 45, 123456789)) # => 20240229T12:30:45.123456789

# Example datetime_microsecond
# call-seq:
#   EFS::DateTime.microsecond(stamp) -> Integer
#
# Return whole microseconds within the second, from 0 to 999,999.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123456789")
p dt.microsecond(stamp) # => 123456

# Example datetime_millisecond
# call-seq:
#   EFS::DateTime.millisecond(stamp) -> Integer
#
# Return the millisecond within the current second.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.millisecond(stamp) # => 123

# Example datetime_minute
# call-seq:
#   EFS::DateTime.minute(stamp) -> Integer
#
# Return the minute within the current hour.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.minute(stamp) # => 30

# Example datetime_month
# call-seq:
#   EFS::DateTime.month(stamp) -> Integer
#
# Return the month number, from 1 through 12.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.month(stamp) # => 2

# Example datetime_month_length
# call-seq:
#   EFS::DateTime.month_length(month, leap) -> Integer
#
# Return the length of a month from 1 through 12 given the leap-year flag.

dt = EFS::DateTime
p dt.month_length(2, true) # => 29
p dt.month_length(2, false) # => 28

# Example datetime_month_offset
# call-seq:
#   EFS::DateTime.month_offset(month, leap) -> Integer
#
# Count complete days from January 1 to the start of a month from 1 through 12.

dt = EFS::DateTime
p dt.month_offset(3, true) # => 60
p dt.month_offset(3, false) # => 59

# Example datetime_nanosecond
# call-seq:
#   EFS::DateTime.nanosecond(stamp) -> Integer
#
# Return nanoseconds within the second, from 0 to 999,999,999.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123456789")
p dt.nanosecond(stamp) # => 123456789

# Example datetime_non_leap_days
# call-seq:
#   EFS::DateTime.non_leap_days(first, last) -> Integer
#
# Count days in a forward interval, skipping any February 29 after the start through the
# end date.

dt = EFS::DateTime
p dt.non_leap_days(dt.date(20240228), dt.date(20240301)) # => 1

# Example datetime_now
# call-seq:
#   EFS::DateTime.now -> Integer
#
# Read local date and time at system clock resolution. Packed timestamps do not store a
# time zone.

dt = EFS::DateTime
now = dt.now
p dt.is_valid_date(now) # => true
p dt.get(now).size # => 7

# Example datetime_parse
# call-seq:
#   EFS::DateTime.parse(text) -> Integer
#
# Parse a compact or hyphenated date, a named month, a numeric date with slashes or dots,
# or a timestamp with 3, 6 or 9 fractional digits. Ambiguous slash dates use the month first. Invalid
# input raises EFS::Error.

dt = EFS::DateTime
p dt.get(dt.parse("20240229T12:30:45.123")) # => [2024, 2, 29, 12, 30, 45, 123]
p dt.get_ymd(dt.parse("03/04/2024")) # => [2024, 3, 4]

# Example datetime_second
# call-seq:
#   EFS::DateTime.second(stamp) -> Integer
#
# Return the whole second within the current minute.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.second(stamp) # => 45

# Example datetime_set_ymd
# call-seq:
#   EFS::DateTime.set_ymd(year, month, day, check = true) -> Integer
#
# Construct midnight from civil fields. Invalid dates raise EFS::Error or return zero
# when checking is disabled.

dt = EFS::DateTime
p dt.to_s(dt.set_ymd(2024, 2, 29)) # => "20240229"
p dt.set_ymd(2023, 2, 29, false) # => 0

# Example datetime_start_of_day
# call-seq:
#   EFS::DateTime.start_of_day(stamp) -> Integer
#
# Preserve the civil date and clear all time fields.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.to_s(dt.start_of_day(stamp)) # => "20240229"

# Example datetime_third_wednesday_of_month
# call-seq:
#   EFS::DateTime.third_wednesday_of_month(stamp) -> Integer
#
# Move to the third Wednesday of the same month, preserving the time of day.

dt = EFS::DateTime
stamp = dt.make(2024, 2, 10, 12, 30)
p dt.to_s(dt.third_wednesday_of_month(stamp)) # => "20240221T12:30:00.000"

# Example datetime_time
# call-seq:
#   EFS::DateTime.time(stamp) -> Integer
#
# Return whole milliseconds since midnight without checking the timestamp.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.time(stamp) # => 45045123

# Example datetime_to_s
# call-seq:
#   EFS::DateTime.to_s(stamp) -> String
#   EFS::DateTime.to_s(stamp, format) -> String
#   EFS::DateTime.to_s() -> String
#
# Format midnight as YYYYMMDD and other times with 3, 6 or 9 fractional digits. Use an EFS::FORMAT_*
# constant to select a style. Invalid timestamps yield "InvalidDay". With no arguments
# Ruby returns the module name.

dt = EFS::DateTime
stamp = dt.make(2024, 2, 29, 12, 30)
p dt.to_s(stamp) # => "20240229T12:30:00.000"
p dt.to_s(stamp, EFS::FORMAT_EUROPEAN) # => "29/02/2024"
p dt.to_s # => "EFS::DateTime"

# Example datetime_to_string
# call-seq:
#   EFS::DateTime.to_string(stamp, format = Format_Summit) -> String
#
# Format just the date. Choose a DateTime::Format_* constant for a different style.
# Invalid timestamps yield "InvalidDay".

dt = EFS::DateTime
stamp = dt.make(2024, 2, 29, 12, 30)
p dt.to_string(stamp) # => "20240229"
p dt.to_string(stamp, dt::Format_Finnish) # => "29.02.2024"

# Example datetime_to_yyyymmdd
# call-seq:
#   EFS::DateTime.to_yyyymmdd(stamp) -> Integer
#
# Return the year, month and day as one YYYYMMDD integer. The time of day is discarded.

dt = EFS::DateTime
stamp = dt.make(2024, 2, 29, 14, 30)
p dt.to_yyyymmdd(stamp) # => 20240229

# Example datetime_today
# call-seq:
#   EFS::DateTime.today -> Integer
#
# Read the local civil date at midnight. The date depends on the system clock and local
# time zone.

dt = EFS::DateTime
today = dt.today
p dt.get(today).last(4) # => [0, 0, 0, 0]

# Example datetime_week_day
# call-seq:
#   EFS::DateTime.week_day(stamp) -> Integer
#
# Return the Sunday-based weekday number for a valid timestamp.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.week_day(stamp) # => 5

# Example datetime_weekday
# call-seq:
#   EFS::DateTime.weekday(stamp) -> Integer
#
# Return the weekday number, with EFS::SUNDAY equal to 1 and EFS::SATURDAY equal to 7.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.weekday(stamp) # => 5

# Example datetime_year
# call-seq:
#   EFS::DateTime.year(stamp) -> Integer
#
# Return the calendar year.

dt = EFS::DateTime
stamp = dt.parse("20240229T12:30:45.123")
p dt.year(stamp) # => 2024

# Example datetime_year_offset
# call-seq:
#   EFS::DateTime.year_offset(year) -> Integer
#
# Count complete days before January 1 of the given year, starting at 1900-01-01.
# Supported years run from 1900 to 2258.

dt = EFS::DateTime
p dt.year_offset(1900) # => 0
p dt.year_offset(1901) # => 365

# Generated by bindings/generate_time.py for date examples
# Example datetime_fractional_day_of_year
# call-seq:
#   EFS::DateTime.fractional_day_of_year(stamp, [split])
#
# Return the one-based civil day with its fraction. Set split to true for [day, nanoseconds
# since midnight].

stamp = EFS::DateTime.make(2024, 2, 29, 12)
result = EFS::DateTime.fractional_day_of_year(stamp)
puts(format("%.6f", result))  # => 60.500000

# Keep one nanosecond past noon as an integer. Print the ordinal and nanoseconds since midnight.
precise = EFS::DateTime.make_ns(2024, 2, 29, 12, 0, 0, 1)
result = EFS::DateTime.fractional_day_of_year(precise, true)
puts(result[0])  # => 60
puts(result[1])  # => 43200000000001

# Example datetime_from_fractional_day_of_year
# call-seq:
#   EFS::DateTime.from_fractional_day_of_year(year, ordinal)
#
# Pack a year and an ordinal given as a number or [day, nanoseconds since midnight].

result = EFS::DateTime.from_fractional_day_of_year(2024, 60.5)
puts(EFS::DateTime.to_s(result))  # => 20240229T12:00:00.000

# Restore leap day at one nanosecond past noon from the exact pair.
result = EFS::DateTime.from_fractional_day_of_year(2024, [60, 43200000000001])
puts(EFS::DateTime.to_s(result))  # => 20240229T12:00:00.000000001

# Example datetime_parse_tle_epoch
# call-seq:
#   EFS::DateTime.parse_tle_epoch(text)
#
# Read YYDDD.dddddddd or columns 19 through 32 of a first TLE line into a UTC timestamp. Years
# span 1957 through 2056.

result = EFS::DateTime.parse_tle_epoch("00179.78495062")
puts(EFS::DateTime.to_s(result))  # => 20000627T18:50:19.733568

# Extract the same timestamp directly from the first line of the Vanguard 1 elements.
line = "1 00005U 58002B   00179.78495062  .00000023  00000-0  28098-4 0  4753"
result = EFS::DateTime.parse_tle_epoch(line)
puts(EFS::DateTime.to_s(result))  # => 20000627T18:50:19.733568

# Example datetime_format_tle_epoch
# call-seq:
#   EFS::DateTime.format_tle_epoch(stamp)
#
# Round a UTC calendar timestamp to the nearest TLE tick of 864 microseconds.

satellite = EFS::DateTime.parse_tle_epoch("00179.78495062")
result = EFS::DateTime.format_tle_epoch(satellite)
puts(result)  # => 00179.78495062

# Rounding a half tick forward at year end carries the epoch into 2000.
boundary = EFS::DateTime.make_ns(1999, 12, 31, 23, 59, 59, 999568000)
result = EFS::DateTime.format_tle_epoch(boundary)
puts(result)  # => 00001.00000000
# End generated date examples
