# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : __init__.py
# * Date    : 12/18/2026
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

"""EFS civil time, intervals and time scales.

Timestamp integers store the one-based day number above 47 low bits of
nanoseconds since midnight. Day 1 is 1900-01-01. The last date is 2258-11-10.
Calendar fields are
returned as lists. Domain failures raise Error. The portable API uses snake_case.
"""
from . import _efs

SUNDAY = _efs.efs_SUNDAY
MONDAY = _efs.efs_MONDAY
TUESDAY = _efs.efs_TUESDAY
WEDNESDAY = _efs.efs_WEDNESDAY
THURSDAY = _efs.efs_THURSDAY
FRIDAY = _efs.efs_FRIDAY
SATURDAY = _efs.efs_SATURDAY
JANUARY = _efs.efs_JANUARY
FEBRUARY = _efs.efs_FEBRUARY
MARCH = _efs.efs_MARCH
APRIL = _efs.efs_APRIL
MAY = _efs.efs_MAY
JUNE = _efs.efs_JUNE
JULY = _efs.efs_JULY
AUGUST = _efs.efs_AUGUST
SEPTEMBER = _efs.efs_SEPTEMBER
OCTOBER = _efs.efs_OCTOBER
NOVEMBER = _efs.efs_NOVEMBER
DECEMBER = _efs.efs_DECEMBER
FORMAT_SUMMIT = _efs.efs_FORMAT_SUMMIT
FORMAT_MATLAB = _efs.efs_FORMAT_MATLAB
FORMAT_MATLAB_TEFSE = _efs.efs_FORMAT_MATLAB_TEFSE
FORMAT_FULL = _efs.efs_FORMAT_FULL
FORMAT_EUROPEAN = _efs.efs_FORMAT_EUROPEAN
FORMAT_FINNISH = _efs.efs_FORMAT_FINNISH
FORMAT_DATETIME = _efs.efs_FORMAT_DATETIME
PERIOD_NONE = _efs.efs_PERIOD_NONE
PERIOD_ZERO = _efs.efs_PERIOD_ZERO
PERIOD_DAILY = _efs.efs_PERIOD_DAILY
PERIOD_WEEKLY = _efs.efs_PERIOD_WEEKLY
PERIOD_MONTHLY = _efs.efs_PERIOD_MONTHLY
PERIOD_YEARLY = _efs.efs_PERIOD_YEARLY
PERIOD_QUARTERLY = _efs.efs_PERIOD_QUARTERLY
PERIOD_SEMIANNUAL = _efs.efs_PERIOD_SEMIANNUAL
PERIOD_NIU = _efs.efs_PERIOD_NIU

class Error(Exception):
    """An exception with the original EFS diagnostic."""

    def __init__(self, *args):
        super().__init__(_efs.error_new(*args))

    @staticmethod
    def from_stream(text):
        """Create an exception from the complete contents of a native string stream."""
        return Error(_efs.error_from_stream(text))

    @staticmethod
    def new(*args):
        """Construct an exception carrying the native diagnostic.

        new()
        new(message)"""
        return Error(*args)

    def to_char(self):
        """Copy the C string diagnostic into Python. The first zero byte terminates this
        representation."""
        return _efs.error_to_char(self.args[0])

    def to_s(self):
        """Return the diagnostic as a Python string, including any embedded zero bytes."""
        return _efs.error_to_s(self.args[0])

    def why(self):
        """Read the diagnostic from an EFS exception. Catch efs.Error around calls that can
        reject their input."""
        return _efs.error_why(self.args[0])

_efs.Error = Error

class Term:
    """A signed interval. Construct with Term("M03") or Term(PERIOD_MONTHLY, 3)."""

    __slots__ = ("_parts", "_frozen")

    def __init__(self, *args):
        self._parts = _efs.term_new(*args)
        self._frozen = False

    @classmethod
    def _from_parts(cls, parts):
        term = cls.__new__(cls)
        term._parts = parts
        term._frozen = False
        return term

    def __copy__(self):
        return self.initialize_copy(self)

    def __str__(self):
        return self.to_s()

    def __eq__(self, other):
        # M12 and Y01 are different terms.
        return self._parts == other._parts if isinstance(other, Term) else NotImplemented

    def __hash__(self):
        # Do not change a term while a dictionary or set holds it.
        return hash(self._parts)

    def freeze(self):
        """Prevent further updates to this term."""
        self._frozen = True
        return self

    def _update(self, parts):
        if self._frozen:
            raise TypeError("cannot modify a frozen term")
        self._parts = parts

    @staticmethod
    def add_term(stamp, term, *args):
        """Shift by a term with an optional multiplier and target day."""
        return _efs.term_add_term(stamp, term, *args)

    @staticmethod
    def checked_term_offset(value):
        """Check that a signed 64-bit offset fits a native 32-bit step. Excessive offsets raise
        efs.Error."""
        return _efs.term_checked_term_offset(value)

    def frequency(self):
        """Divide the nominal units per year by the signed step. A zero step gives zero."""
        return _efs.term_frequency(self)

    @staticmethod
    def from_dates(first, last):
        """Return a monthly term when day numbers match and a daily term otherwise. Identical
        dates produce M00."""
        return Term._from_parts(_efs.term_from_dates(first, last))

    @staticmethod
    def from_stream(text):
        """Read the first whitespace-delimited term code using the native stream extractor.
        Missing or invalid tokens raise efs.Error."""
        return Term._from_parts(_efs.term_from_stream(text))

    @staticmethod
    def from_string(code):
        """Parse an uppercase period and exactly two ASCII digits. Z00 denotes the explicit
        zero period. Signs and spaces raise efs.Error."""
        return Term._from_parts(_efs.term_from_string(code))

    @staticmethod
    def from_string_positive_step(code):
        """Parse an uppercase period and exactly two ASCII digits. Z00 denotes the explicit
        zero period. Signs and spaces raise efs.Error."""
        return Term._from_parts(_efs.term_from_string_positive_step(code))

    def get_frequency(self):
        """Divide the nominal units per year by the signed step. A zero step gives zero."""
        return _efs.term_get_frequency(self)

    def get_period(self):
        """Return the stored period code."""
        return _efs.term_get_period(self)

    def get_step(self):
        """Return the signed count of units."""
        return _efs.term_get_step(self)

    def get_years(self):
        """Express the term in nominal years, using 365.242 days or 52 weeks per year."""
        return _efs.term_get_years(self)

    @staticmethod
    def infer_from_dates(first, last):
        """Infer years, half years or months when the day numbers match and days otherwise.
        Equal dates produce Z00."""
        return Term._from_parts(_efs.term_infer_from_dates(first, last))

    @staticmethod
    def initialize_copy(other):
        """Copy the period and step into an independent term."""
        return Term._from_parts(_efs.term_initialize_copy(other))

    def is_daily(self):
        """Test whether the term is measured in days. The step does not affect the result."""
        return _efs.term_is_daily(self)

    def is_monthly(self):
        """Test whether the term is measured in months. The step does not affect the result."""
        return _efs.term_is_monthly(self)

    def is_negative(self):
        """Test whether the term has a negative step."""
        return _efs.term_is_negative(self)

    def is_quarterly(self):
        """Test whether the term is measured in quarters. The step does not affect the result."""
        return _efs.term_is_quarterly(self)

    def is_semi_annual(self):
        """Test whether the term is measured in half years. The step does not affect the
        result."""
        return _efs.term_is_semi_annual(self)

    def is_weekly(self):
        """Test whether the term is measured in weeks. The step does not affect the result."""
        return _efs.term_is_weekly(self)

    def is_yearly(self):
        """Test whether the term is measured in years. The step does not affect the result."""
        return _efs.term_is_yearly(self)

    def is_zero(self):
        """Test for the explicit Z00 period. A daily term with a zero step still has daily
        units."""
        return _efs.term_is_zero(self)

    @staticmethod
    def new(*args):
        """Construct a term from a strict three-character code, a period and signed count, or a
        copy. The default is zero daily steps. Use an uppercase unit followed by exactly two
        digits, such as M03. Negative steps require the numeric form.

        new()
        new(code)
        new(period, step = 1)
        new(other)"""
        return Term(*args)

    @property
    def period(self):
        """Return the stored period code."""
        return _efs.term_period(self)

    @period.setter
    def period(self, period):
        """Change the unit without rescaling the step."""
        self._update(_efs.term_period_assignment(self, period))

    @staticmethod
    def period_from_string(name):
        """Resolve a full period name, ignoring case and surrounding whitespace."""
        return _efs.term_period_from_string(name)

    @staticmethod
    def period_to_s(period):
        """Return the full period name. PERIOD_NONE yields "NONE"."""
        return _efs.term_period_to_s(period)

    @staticmethod
    def period_to_string(period):
        """Return the full period name. PERIOD_NONE yields "None"."""
        return _efs.term_period_to_string(period)

    def replace(self, other):
        """Copy the period and step from another term into this object and return the receiver."""
        self._update(_efs.term_replace(self, other))
        return self

    @staticmethod
    def same_period(first, last, period):
        """Compare civil periods. The monthly rule compares month numbers across years. Use
        efs.DateTime.same_period when the year must also match."""
        return _efs.term_same_period(first, last, period)

    def set_period(self, period):
        """Change the unit without rescaling the step."""
        self._update(_efs.term_set_period(self, period))

    def set_step(self, step):
        """Set the signed number of units without changing the period."""
        self._update(_efs.term_set_step(self, step))

    @property
    def step(self):
        """Return the signed count of units."""
        return _efs.term_step(self)

    @step.setter
    def step(self, step):
        """Set the signed number of units without changing the period."""
        self._update(_efs.term_step_assignment(self, step))

    def to_s(self):
        """Format the term as a three-character code. Negative counts, counts above 99 and
        unrepresentable periods raise efs.Error."""
        return _efs.term_to_s(self)

    def to_stream(self):
        """Serialize a term using the native stream insertion operator. The returned code can
        be read by efs.Term.from_stream."""
        return _efs.term_to_stream(self)

    def to_string(self):
        """Format the term as a three-character code. Negative counts, counts above 99 and
        unrepresentable periods raise efs.Error."""
        return _efs.term_to_string(self)

    def years(self):
        """Express the term in nominal years, using 365.242 days or 52 weeks per year."""
        return _efs.term_years(self)

class DateTime:
    """Civil dates, clock readings, intervals and time-scale conversions."""

    FORMAT_SUMMIT = _efs.datetime_Format_Summit
    FORMAT_MATLAB = _efs.datetime_Format_Matlab
    FORMAT_MATLAB_TERSE = _efs.datetime_Format_Matlab_Terse
    FORMAT_FULL = _efs.datetime_Format_Full
    FORMAT_EUROPEAN = _efs.datetime_Format_European
    FORMAT_FINNISH = _efs.datetime_Format_Finnish
    DATE_PART = _efs.datetime_DATE_PART
    MIN_MILLISECOND = _efs.datetime_MIN_MILLISECOND
    MAX_MILLISECOND = _efs.datetime_MAX_MILLISECOND
    NS_PER_MS = _efs.datetime_NS_PER_MS
    MAX_NANOSECOND = _efs.datetime_MAX_NANOSECOND
    MIN_YEAR = _efs.datetime_MIN_YEAR
    MAX_YEAR = _efs.datetime_MAX_YEAR
    MIN_DATE = _efs.datetime_MIN_DATE
    MAX_DATE = _efs.datetime_MAX_DATE
    MIN_DATETIME = _efs.datetime_MIN_DATETIME
    MAX_DATETIME = _efs.datetime_MAX_DATETIME
    INVALID_DATETIME = _efs.datetime_INVALID_DATETIME

    @staticmethod
    def add_days(stamp, days):
        """Add calendar days and preserve the clock time."""
        return _efs.datetime_add_days(stamp, days)

    @staticmethod
    def add_hours(stamp, hours):
        """Shift by a signed number of hours across midnight. Each civil day has 24 hours."""
        return _efs.datetime_add_hours(stamp, hours)

    @staticmethod
    def add_microseconds(stamp, microseconds):
        """Shift by signed microseconds, preserving any remaining nanoseconds."""
        return _efs.datetime_add_microseconds(stamp, microseconds)

    @staticmethod
    def add_nanoseconds(stamp, nanoseconds):
        """Shift by signed nanoseconds, carrying across midnight."""
        return _efs.datetime_add_nanoseconds(stamp, nanoseconds)

    @staticmethod
    def add_milliseconds(stamp, milliseconds):
        """Shift by a signed number of milliseconds across midnight. Each civil day has 24
        hours."""
        return _efs.datetime_add_milliseconds(stamp, milliseconds)

    @staticmethod
    def add_minutes(stamp, minutes):
        """Shift by a signed number of minutes across midnight. Each civil day has 24 hours."""
        return _efs.datetime_add_minutes(stamp, minutes)

    @staticmethod
    def add_months(stamp, months, target=0, nearest=False):
        """Add months and preserve the clock time. Optional targeting selects a weekday or day of month."""
        return _efs.datetime_add_months(stamp, months, target, nearest)

    @staticmethod
    def add_seconds(stamp, seconds):
        """Shift by a signed number of seconds across midnight. Each civil day has 24 hours."""
        return _efs.datetime_add_seconds(stamp, seconds)

    @staticmethod
    def add_term(stamp, term, *args):
        """Shift by a term with an optional multiplier and target day."""
        return _efs.datetime_add_term(stamp, term, *args)

    @staticmethod
    def add_weeks(stamp, weeks, target=0, nearest=False):
        """Add weeks and preserve the clock time. Optional targeting selects a weekday or day of month."""
        return _efs.datetime_add_weeks(stamp, weeks, target, nearest)

    @staticmethod
    def add_years(stamp, years, target=0, nearest=False):
        """Add years and preserve the clock time. Optional targeting selects a weekday or day of month."""
        return _efs.datetime_add_years(stamp, years, target, nearest)

    @staticmethod
    def big_year(year):
        """Expand 0 through 50 into 2000 through 2050 and 51 through 99 into 1951 through 1999."""
        return _efs.datetime_big_year(year)

    @staticmethod
    def date(*args):
        """Parse text or construct midnight from civil fields or an eight-digit integer. A
        single integer at least MIN_DATETIME selects the packed timestamp overload and
        returns its one-based day number. Pass False for check to return zero on invalid
        fields.

        date(text)
        date(year, month, day, check = True)
        date(yyyymmdd, check = True)
        date(stamp)"""
        return _efs.datetime_date(*args)

    @staticmethod
    def day(stamp):
        """Return the day of the month starting at one."""
        return _efs.datetime_day(stamp)

    @staticmethod
    def day_number(stamp):
        """Extract the one-based day count since 1900-01-01 without validating the
        timestamp."""
        return _efs.datetime_day_number(stamp)

    @staticmethod
    def day_of_month(stamp):
        """Return the one-based calendar day within its month."""
        return _efs.datetime_day_of_month(stamp)

    @staticmethod
    def day_of_week(text):
        """Look up a weekday by the first three letters of its English name. An unknown name
        returns zero."""
        return _efs.datetime_day_of_week(text)

    @staticmethod
    def day_of_week_name(weekday):
        """Return the English name for a Sunday-based weekday number. An invalid number yields
        "Unknown"."""
        return _efs.datetime_day_of_week_name(weekday)

    @staticmethod
    def day_of_week_name_upper(weekday):
        """Return the uppercase English name for a Sunday-based weekday number. An invalid
        number yields "Unknown"."""
        return _efs.datetime_day_of_week_name_upper(weekday)

    @staticmethod
    def day_of_week_short_name(weekday):
        """Return the three-letter English abbreviation for a Sunday-based weekday number. An
        invalid number yields "NaD"."""
        return _efs.datetime_day_of_week_short_name(weekday)

    @staticmethod
    def day_of_year(*args):
        """Return the ordinal day within the year. January 1 is day one.

        day_of_year(stamp)
        day_of_year(year, month, day)"""
        return _efs.datetime_day_of_year(*args)

    @staticmethod
    def days_between(first, last):
        """Count the signed difference between civil day numbers. Time fields are ignored."""
        return _efs.datetime_days_between(first, last)

    @staticmethod
    def days_in_month(*args):
        """Return the number of days in a month, accounting for leap years. Invalid months
        raise efs.Error.

        days_in_month(stamp)
        days_in_month(year, month)"""
        return _efs.datetime_days_in_month(*args)

    @staticmethod
    def easter_monday(year):
        """Return the one-based day of the year for Easter Monday. Calendar years outside 1900
        through 2099 raise efs.Error."""
        return _efs.datetime_easter_monday(year)

    @staticmethod
    def first_date_in_month(stamp):
        """Move to the first calendar day of the same month, preserving the time of day."""
        return _efs.datetime_first_date_in_month(stamp)

    @staticmethod
    def from_string(text):
        """Parse a date or timestamp using the same rules as parse. A missing time means
        midnight."""
        return _efs.datetime_from_string(text)

    @staticmethod
    def from_yyyymmdd(*args):
        """Convert a decimal YYYYMMDD integer to a packed timestamp at midnight. Invalid dates
        raise efs.Error when checked and return zero otherwise.

        from_yyyymmdd(yyyymmdd, check = True)"""
        return _efs.datetime_from_yyyymmdd(*args)

    @staticmethod
    def get_ns(stamp):
        """Return year, month, day, hour, minute, second and nanosecond in order."""
        return _efs.datetime_get_ns(stamp)

    @staticmethod
    def get(*args):
        """Return year, month, day, hour, minute, second and millisecond in order. Choose 3 for
        just the civil date or 7 for all fields. Other field counts raise ValueError.

        get(stamp)
        get(stamp, fields)"""
        return _efs.datetime_get(*args)

    @staticmethod
    def get_ymd(stamp):
        """Return the calendar year, month and day, ignoring any time fields."""
        return _efs.datetime_get_ymd(stamp)

    @staticmethod
    def hour(stamp):
        """Return the hour on the 24-hour clock."""
        return _efs.datetime_hour(stamp)

    @staticmethod
    def is_day_in_month(year, month, day):
        """Check whether a day exists in the given month and year."""
        return _efs.datetime_is_day_in_month(year, month, day)

    @staticmethod
    def is_end_of_february(year, month, day):
        """Check whether the day is the final day of February for that year."""
        return _efs.datetime_is_end_of_february(year, month, day)

    @staticmethod
    def is_leap_year(year):
        """Apply the Gregorian leap-year rule, including the century exception."""
        return _efs.datetime_is_leap_year(year)

    @staticmethod
    def is_valid_date(*args):
        """Check the year, month and day or validate a packed timestamp including its time
        fields.

        is_valid_date(stamp)
        is_valid_date(year, month, day)"""
        return _efs.datetime_is_valid_date(*args)

    @staticmethod
    def is_week_day(stamp):
        """Check for Monday through Friday."""
        return _efs.datetime_is_week_day(stamp)

    @staticmethod
    def is_weekend(stamp):
        """Check whether the date falls on Saturday or Sunday."""
        return _efs.datetime_is_weekend(stamp)

    @staticmethod
    def last_date_in_month(stamp):
        """Move to the last calendar day of the same month, preserving the time of day."""
        return _efs.datetime_last_date_in_month(stamp)

    @staticmethod
    def little_year(year):
        """Reduce years 1951 through 2050 to two digits. Other years pass through unchanged."""
        return _efs.datetime_little_year(year)

    @staticmethod
    def make_ns(year, month, day, hour, minute, second, nanosecond):
        """Build a timestamp with a fractional second from 0 to 999,999,999 nanoseconds."""
        return _efs.datetime_make_ns(year, month, day, hour, minute, second, nanosecond)

    @staticmethod
    def make(*args):
        """Build a packed timestamp. Hours run from 0 to 23 and milliseconds from 0 to 999.
        Invalid fields raise efs.Error unless check is False, which returns zero. The text
        form uses parse.

        make(year, month, day, hour = 0, minute = 0, second = 0, millisecond = 0, check = True)
        make(text)"""
        return _efs.datetime_make(*args)

    @staticmethod
    def microsecond(stamp):
        """Return whole microseconds within the second, from 0 to 999,999."""
        return _efs.datetime_microsecond(stamp)

    @staticmethod
    def nanosecond(stamp):
        """Return nanoseconds within the second, from 0 to 999,999,999."""
        return _efs.datetime_nanosecond(stamp)

    @staticmethod
    def millisecond(stamp):
        """Return the millisecond within the current second."""
        return _efs.datetime_millisecond(stamp)

    @staticmethod
    def minute(stamp):
        """Return the minute within the current hour."""
        return _efs.datetime_minute(stamp)

    @staticmethod
    def month(stamp):
        """Return the month number, from 1 through 12."""
        return _efs.datetime_month(stamp)

    @staticmethod
    def month_length(month, leap):
        """Return the length of a month from 1 through 12 given the leap-year flag."""
        return _efs.datetime_month_length(month, leap)

    @staticmethod
    def month_offset(month, leap):
        """Count complete days from January 1 to the start of a month from 1 through 12."""
        return _efs.datetime_month_offset(month, leap)

    @staticmethod
    def non_leap_days(first, last):
        """Count days in a forward interval, skipping any February 29 after the start through
        the end date."""
        return _efs.datetime_non_leap_days(first, last)

    @staticmethod
    def now():
        """Read local date and time at system clock resolution. Packed timestamps do not store
        a time zone."""
        return _efs.datetime_now()

    @staticmethod
    def parse(text):
        """Parse a compact or hyphenated date, a named month, a numeric date with slashes or
        dots, or a timestamp with 3, 6 or 9 fractional digits. Ambiguous slash dates use the month first.
        Invalid input raises efs.Error."""
        return _efs.datetime_parse(text)

    @staticmethod
    def same_period(first, last, period):
        """Compare civil periods, ignoring time. Weeks start on Sunday. Monthly comparisons
        include the year. Quarterly and semiannual comparisons allow spans up to three and
        six months respectively."""
        return _efs.datetime_same_period(first, last, period)

    @staticmethod
    def second(stamp):
        """Return the whole second within the current minute."""
        return _efs.datetime_second(stamp)

    @staticmethod
    def set_ymd(*args):
        """Construct midnight from civil fields. Invalid dates raise efs.Error or return zero
        when checking is disabled.

        set_ymd(year, month, day, check = True)"""
        return _efs.datetime_set_ymd(*args)

    @staticmethod
    def start_of_day(stamp):
        """Preserve the civil date and clear all time fields."""
        return _efs.datetime_start_of_day(stamp)

    @staticmethod
    def sub_days(stamp, days):
        """Subtract calendar days and preserve the clock time."""
        return _efs.datetime_sub_days(stamp, days)

    @staticmethod
    def sub_months(stamp, months, target=0, nearest=False):
        """Subtract months and preserve the clock time. Optional targeting selects a weekday or day of month."""
        return _efs.datetime_sub_months(stamp, months, target, nearest)

    @staticmethod
    def sub_weeks(stamp, weeks, target=0, nearest=False):
        """Subtract weeks and preserve the clock time. Optional targeting selects a weekday or day of month."""
        return _efs.datetime_sub_weeks(stamp, weeks, target, nearest)

    @staticmethod
    def sub_years(stamp, years, target=0, nearest=False):
        """Subtract years and preserve the clock time. Optional targeting selects a weekday or day of month."""
        return _efs.datetime_sub_years(stamp, years, target, nearest)

    @staticmethod
    def third_wednesday_of_month(stamp):
        """Move to the third Wednesday of the same month, preserving the time of day."""
        return _efs.datetime_third_wednesday_of_month(stamp)

    @staticmethod
    def time(stamp):
        """Return whole milliseconds since midnight without checking the timestamp."""
        return _efs.datetime_time(stamp)

    @staticmethod
    def to_s(*args):
        """Format midnight as YYYYMMDD and other times with 3, 6 or 9 fractional digits. Use an efs.FORMAT_*
        constant to select a style. Invalid timestamps yield "InvalidDay". With no arguments
        Python returns the module name.

        to_s(stamp)
        to_s(stamp, format)
        to_s()"""
        if not args:
            return "efs.DateTime"
        return _efs.datetime_to_s(*args)

    @staticmethod
    def to_string(*args):
        """Format just the date. Choose a DateTime.FORMAT_* constant for a different style.
        Invalid timestamps yield "InvalidDay".

        to_string(stamp, format = FORMAT_SUMMIT)"""
        return _efs.datetime_to_string(*args)

    @staticmethod
    def to_yyyymmdd(stamp):
        """Return the year, month and day as one YYYYMMDD integer. The time of day is
        discarded."""
        return _efs.datetime_to_yyyymmdd(stamp)

    @staticmethod
    def today():
        """Read the local civil date at midnight. The date depends on the system clock and
        local time zone."""
        return _efs.datetime_today()

    @staticmethod
    def week_day(stamp):
        """Return the Sunday-based weekday number for a valid timestamp."""
        return _efs.datetime_week_day(stamp)

    @staticmethod
    def weekday(stamp):
        """Return the weekday number, with efs.SUNDAY equal to 1 and efs.SATURDAY equal to 7."""
        return _efs.datetime_weekday(stamp)

    @staticmethod
    def year(stamp):
        """Return the calendar year."""
        return _efs.datetime_year(stamp)

    @staticmethod
    def year_offset(year):
        """Count complete days before January 1 of the given year, starting at 1900-01-01.
        Supported years run from 1900 to 2258."""
        return _efs.datetime_year_offset(year)

    # Generated by bindings/generate_time.py for dates
    @staticmethod
    def fractional_day_of_year(stamp, split=False):
        """Return the one-based civil day with its fraction. Set split to true for [day, nanoseconds since midnight]."""
        return _efs.datetime_fractional_day_of_year(stamp, split)

    @staticmethod
    def from_fractional_day_of_year(year, ordinal):
        """Pack a year and an ordinal given as a number or [day, nanoseconds since midnight]."""
        return _efs.datetime_from_fractional_day_of_year(year, ordinal)

    @staticmethod
    def parse_tle_epoch(text):
        """Read YYDDD.dddddddd or columns 19 through 32 of a first TLE line into a UTC timestamp. Years span 1957 through 2056."""
        return _efs.datetime_parse_tle_epoch(text)

    @staticmethod
    def format_tle_epoch(stamp):
        """Round a UTC calendar timestamp to the nearest TLE tick of 864 microseconds."""
        return _efs.datetime_format_tle_epoch(stamp)
    # End generated dates

    # Generated by bindings/generate_time.py for time scales
    class TimeScale:
        """Scale-tagged clocks, UTC, GPS and Julian dates."""

        @staticmethod
        def scale_from_string(name):
            """Resolve a scale identifier or alias to its canonical string."""
            return _efs.timescale_scale_from_string(name)

        @staticmethod
        def scale_name(scale):
            """Return the canonical time scale name."""
            return _efs.timescale_scale_name(scale)

        @staticmethod
        def make(scale, year, month, day, hour=0, minute=0, second=0, nanosecond=0, context=None):
            """Construct an epoch with scale, integer stamp and leap_second fields. Omitted time fields default to zero."""
            if context is None:
                return _efs.timescale_make(scale, year, month, day, hour, minute, second, nanosecond)
            return _efs.timescale_make(scale, year, month, day, hour, minute, second, nanosecond, context)

        @staticmethod
        def parse(scale, text, context=None):
            """Parse calendar text into a scale-tagged epoch. UTC leap seconds preserve their label."""
            if context is None:
                return _efs.timescale_parse(scale, text)
            return _efs.timescale_parse(scale, text, context)

        @staticmethod
        def to_s(epoch, context=None):
            """Format an epoch with all nine fractional digits and a Z suffix for UTC."""
            if context is None:
                return _efs.timescale_to_s(epoch)
            return _efs.timescale_to_s(epoch, context)

        @staticmethod
        def convert(epoch, target, context=None):
            """Convert the instant to another clock. UT1 requires a context with dated DUT1 in seconds."""
            if context is None:
                return _efs.timescale_convert(epoch, target)
            return _efs.timescale_convert(epoch, target, context)

        @staticmethod
        def elapsed(start_epoch, end_epoch, context=None, end_context=None):
            """Return elapsed SI time as [floor seconds, nanosecond remainder]. An optional fourth argument supplies a distinct end context."""
            if context is None and end_context is None:
                return _efs.timescale_elapsed(start_epoch, end_epoch)
            if end_context is None:
                return _efs.timescale_elapsed(start_epoch, end_epoch, context)
            return _efs.timescale_elapsed(start_epoch, end_epoch, context, end_context)

        @staticmethod
        def tai_minus_utc(utc, context=None):
            """Return the atomic offset in seconds, including historical fractional drift."""
            if context is None:
                return _efs.timescale_tai_minus_utc(utc)
            return _efs.timescale_tai_minus_utc(utc, context)

        @staticmethod
        def ut1_minus_utc(utc, context):
            """Return DUT1 in seconds using the dated correction or daily interpolation."""
            return _efs.timescale_ut1_minus_utc(utc, context)

        @staticmethod
        def tt_minus_ut1(utc, context=None):
            """Return terrestrial time minus Earth rotation time in seconds. Supply dated DUT1."""
            if context is None:
                return _efs.timescale_tt_minus_ut1(utc)
            return _efs.timescale_tt_minus_ut1(utc, context)

        @staticmethod
        def seconds_of_day(epoch, context=None):
            """Return labeled seconds since midnight, including a possible UTC leap second."""
            if context is None:
                return _efs.timescale_seconds_of_day(epoch)
            return _efs.timescale_seconds_of_day(epoch, context)

        @staticmethod
        def utc_day_length(utc, context=None):
            """Return the length of this UTC date in labeled seconds."""
            if context is None:
                return _efs.timescale_utc_day_length(utc)
            return _efs.timescale_utc_day_length(utc, context)

        @staticmethod
        def julian_date(epoch, origin="JD", context=None):
            """Return a split Julian date with scale, origin, integer day and fraction. Origin defaults to JD and may be MJD."""
            if context is None:
                return _efs.timescale_julian_date(epoch, origin)
            return _efs.timescale_julian_date(epoch, origin, context)

        @staticmethod
        def from_julian_date(date, context=None):
            """Decode the split Julian date returned by julian_date without changing clocks."""
            if context is None:
                return _efs.timescale_from_julian_date(date)
            return _efs.timescale_from_julian_date(date, context)

        @staticmethod
        def julian_centuries(epoch, context=None):
            """Compute Julian centuries of 36525 days from JD 2451545 in the given scale."""
            if context is None:
                return _efs.timescale_julian_centuries(epoch)
            return _efs.timescale_julian_centuries(epoch, context)

        @staticmethod
        def seconds_since_j2000(epoch, context=None, split=False):
            """Measure SI seconds since noon TT on January 1, 2000. Pass true for split to get [floor seconds, nanosecond remainder]."""
            return _efs.timescale_seconds_since_j2000(epoch, context, split)

        @staticmethod
        def from_seconds_since_j2000(seconds, target="TT", context=None):
            """Decode signed seconds or [floor seconds, nanosecond remainder] from J2000. The target defaults to TT."""
            if context is None:
                return _efs.timescale_from_seconds_since_j2000(seconds, target)
            return _efs.timescale_from_seconds_since_j2000(seconds, target, context)

        @staticmethod
        def gps_week(epoch, context=None):
            """Return [full GPS week, nanoseconds of week] without ten-bit truncation."""
            if context is None:
                return _efs.timescale_gps_week(epoch)
            return _efs.timescale_gps_week(epoch, context)

        @staticmethod
        def from_gps_week(week):
            """Decode a pair of full GPS week and nanoseconds of week into a GPS epoch."""
            return _efs.timescale_from_gps_week(week)

        @staticmethod
        def tdb_minus_tt(tt):
            """Evaluate geocentric TDB minus TT in seconds at a TT epoch."""
            return _efs.timescale_tdb_minus_tt(tt)
    # End generated time scales

    class Gregorian:
        """Conversions and validity checks for the packed representation."""

        FIRST_CALENDAR_YEAR = _efs.gregorian_FIRST_CALENDAR_YEAR
        LAST_CALENDAR_YEAR = _efs.gregorian_LAST_CALENDAR_YEAR

        @staticmethod
        def days_before_year(year):
            """Count complete days before January 1 of the given year, starting at 1900-01-01.
            Supported years run from 1900 to 2258."""
            return _efs.gregorian_days_before_year(year)

        @staticmethod
        def decode_unchecked(stamp):
            """Extract the year, month, day and one-based day of year. Python validates the
            timestamp before calling the unchecked C++ helper."""
            return _efs.gregorian_decode_unchecked(stamp)

        @staticmethod
        def encode_yyyymmdd(fields):
            """Convert a decoded list of year, month, day and ordinal to a decimal YYYYMMDD
            integer. The date comes from the first three fields."""
            return _efs.gregorian_encode_yyyymmdd(fields)

        @staticmethod
        def leap(year):
            """Apply the Gregorian divisibility rules to a year."""
            return _efs.gregorian_leap(year)

        @staticmethod
        def midnight(year, month, day):
            """Pack a valid date at midnight. The Python binding checks the fields before invoking
            the native helper."""
            return _efs.gregorian_midnight(year, month, day)

        @staticmethod
        def month_length(month, leap):
            """Return the length of a month from 1 through 12 given the leap-year flag."""
            return _efs.gregorian_month_length(month, leap)

        @staticmethod
        def month_start(month, leap):
            """Count complete days from January 1 to the start of a month from 1 through 12."""
            return _efs.gregorian_month_start(month, leap)

        @staticmethod
        def require_valid(stamp):
            """Return None for a valid timestamp. An invalid packed value raises efs.Error."""
            return _efs.gregorian_require_valid(stamp)

        @staticmethod
        def shift_days(stamp, days):
            """Shift by whole days while preserving time. Return zero if the input or result is
            outside the timestamp range."""
            return _efs.gregorian_shift_days(stamp, days)

        @staticmethod
        def shift_months(stamp, months):
            """Shift by months, clamping the day to month end. Return the timestamp and the zero-
            based month index since January of year zero. Failure returns [0, -1]."""
            return _efs.gregorian_shift_months(stamp, months)

        @staticmethod
        def try_midnight(year, month, day):
            """Pack a date at midnight or return INVALID_DATETIME for invalid fields."""
            return _efs.gregorian_try_midnight(year, month, day)

        @staticmethod
        def valid_timestamp(stamp):
            """Check both the supported day range and the nanoseconds since midnight."""
            return _efs.gregorian_valid_timestamp(stamp)

        @staticmethod
        def weekday_unchecked(stamp):
            """Extract the weekday number with Sunday equal to one. Python validates the timestamp
            before calling the unchecked C++ helper."""
            return _efs.gregorian_weekday_unchecked(stamp)

        @staticmethod
        def year_unchecked(stamp):
            """Extract the calendar year. Python validates the timestamp before calling the
            unchecked C++ helper."""
            return _efs.gregorian_year_unchecked(stamp)
