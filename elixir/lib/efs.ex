# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : efs.ex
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

defmodule EFS.Native do
  @moduledoc false
  @on_load :load_native
  # CMake reads the shared manifests. Hex carries its own copy.
  @bindings if File.regular?(Path.expand("../CMakeLists.txt", __DIR__)),
              do: Path.expand("../../bindings", __DIR__),
              else: Path.expand("../native/bindings", __DIR__)
  @external_resource Path.join(@bindings, "EFSMethods.inc")
  @external_resource Path.join(@bindings, "EFSTimeScaleMethods.inc")

  def load_native do
    # Bind to the selected BEAM file, even if another EFS app is on the code path.
    path =
      case :code.which(__MODULE__) do
        beam when is_list(beam) ->
          ebin = Path.dirname(to_string(beam))
          local = Path.join(ebin, "efs_nif")
          if File.regular?(local <> ".so"), do: local, else: Path.expand("../priv/efs_nif", ebin)

        _ ->
          # The compiler loads EFS.Native before it writes the BEAM file.
          case :code.priv_dir(:ecofinsys_efs) do
            {:error, :bad_name} -> :code.where_is_file(~c"efs_nif.so") |> to_string() |> Path.rootname()
            dir -> Path.join(to_string(dir), "efs_nif")
          end
      end

    :erlang.load_nif(String.to_charlist(path), 0)
  end

  def constants, do: :erlang.nif_error(:nif_not_loaded)

  for [_, group, name] <-
        Regex.scan(~r/EFS_(?:METHOD|TIME)\((\w+), (\w+),/, Enum.map_join(@external_resource, "\n", &File.read!/1)) do
    def unquote(String.to_atom(group <> "_" <> name))(_args),
      do: :erlang.nif_error(:nif_not_loaded)
  end
end

defmodule EFS do
  @moduledoc "Constants for dates and intervals."

  for {key, value} <- EFS.Native.constants(),
      "efs_" <> name <- [Atom.to_string(key)] do
    @doc "Native constant #{name}."
    def unquote(String.to_atom(String.downcase(name)))(), do: unquote(value)
  end
end

defmodule EFS.Error do
  @moduledoc "Exception carrying a native EFS diagnostic."
  defexception [:message]

  @doc "Create an exception from the complete contents of a native string stream."
  def from_stream(text), do: %__MODULE__{message: EFS.Native.error_from_stream({text})}

  @doc "Construct an exception carrying the native diagnostic."
  def new(), do: %__MODULE__{message: EFS.Native.error_new({})}

  @doc "Construct an exception carrying the native diagnostic."
  def new(message), do: %__MODULE__{message: EFS.Native.error_new({message})}

  @doc "Copy the C string diagnostic into Elixir. The first zero byte terminates this representation."
  def to_char(%__MODULE__{message: message}), do: EFS.Native.error_to_char({message})

  @doc "Return the diagnostic as a Elixir string, including any embedded zero bytes."
  def to_s(%__MODULE__{message: message}), do: EFS.Native.error_to_s({message})

  @doc "Read the diagnostic from an EFS exception. Rescue EFS.Error around calls that can reject their input."
  def why(%__MODULE__{message: message}), do: EFS.Native.error_why({message})
end

defmodule EFS.Term do
  @moduledoc "Immutable period and step. Use new/1 with a code such as M03. Setters return a new term."
  @enforce_keys [:period, :step]
  defstruct [:period, :step]

  @doc "Shift by a calendar interval."
  def add_term(stamp, term), do: EFS.Native.term_add_term({stamp, term})

  @doc "Shift by a calendar interval."
  def add_term(stamp, term, times), do: EFS.Native.term_add_term({stamp, term, times})

  @doc "Shift by a calendar interval."
  def add_term(stamp, term, times, target, nearest),
    do: EFS.Native.term_add_term({stamp, term, times, target, nearest})

  @doc "Check that a signed 64-bit offset fits a native 32-bit step. Excessive offsets raise EFS.Error."
  def checked_term_offset(value), do: EFS.Native.term_checked_term_offset({value})

  @doc "Divide the nominal units per year by the signed step. A zero step gives zero."
  def frequency(term), do: EFS.Native.term_frequency({term})

  @doc "Return a monthly term when day numbers match and a daily term otherwise. Identical dates produce M00."
  def from_dates(first, last), do: EFS.Native.term_from_dates({first, last})

  @doc "Read the first whitespace-delimited term code using the native stream extractor. Missing or invalid tokens raise EFS.Error."
  def from_stream(text), do: EFS.Native.term_from_stream({text})

  @doc "Parse an uppercase period and exactly two ASCII digits. Z00 denotes the explicit zero period. Signs and spaces raise EFS.Error."
  def from_string(code), do: EFS.Native.term_from_string({code})

  @doc "Parse an uppercase period and exactly two ASCII digits. Z00 denotes the explicit zero period. Signs and spaces raise EFS.Error."
  def from_string_positive_step(code), do: EFS.Native.term_from_string_positive_step({code})

  @doc "Divide the nominal units per year by the signed step. A zero step gives zero."
  def get_frequency(term), do: EFS.Native.term_get_frequency({term})

  @doc "Return the stored period code."
  def get_period(term), do: EFS.Native.term_get_period({term})

  @doc "Return the signed count of units."
  def get_step(term), do: EFS.Native.term_get_step({term})

  @doc "Express the term in nominal years, using 365.242 days or 52 weeks per year."
  def get_years(term), do: EFS.Native.term_get_years({term})

  @doc "Infer years, half years or months when the day numbers match and days otherwise. Equal dates produce Z00."
  def infer_from_dates(first, last), do: EFS.Native.term_infer_from_dates({first, last})

  @doc "Copy the period and step into an independent term."
  def initialize_copy(other), do: EFS.Native.term_initialize_copy({other})

  @doc "Test whether the term is measured in days. The step does not affect the result."
  def is_daily(term), do: EFS.Native.term_is_daily({term})

  @doc "Test whether the term is measured in months. The step does not affect the result."
  def is_monthly(term), do: EFS.Native.term_is_monthly({term})

  @doc "Test whether the term has a negative step."
  def is_negative(term), do: EFS.Native.term_is_negative({term})

  @doc "Test whether the term is measured in quarters. The step does not affect the result."
  def is_quarterly(term), do: EFS.Native.term_is_quarterly({term})

  @doc "Test whether the term is measured in half years. The step does not affect the result."
  def is_semi_annual(term), do: EFS.Native.term_is_semi_annual({term})

  @doc "Test whether the term is measured in weeks. The step does not affect the result."
  def is_weekly(term), do: EFS.Native.term_is_weekly({term})

  @doc "Test whether the term is measured in years. The step does not affect the result."
  def is_yearly(term), do: EFS.Native.term_is_yearly({term})

  @doc "Test for the explicit Z00 period. A daily term with a zero step still has daily units."
  def is_zero(term), do: EFS.Native.term_is_zero({term})

  @doc "Construct a term from a code, a numeric period with optional step, or another term."
  def new(), do: EFS.Native.term_new({})

  @doc "Construct a term from a code, a numeric period with optional step, or another term."
  def new(code_or_period_or_term), do: EFS.Native.term_new({code_or_period_or_term})

  @doc "Construct a term from a code, a numeric period with optional step, or another term."
  def new(period, step), do: EFS.Native.term_new({period, step})

  @doc "Return the stored period code."
  def period(term), do: EFS.Native.term_period({term})

  @doc "Change the unit without rescaling the step. Return the updated term."
  def period_assignment(term, period), do: EFS.Native.term_period_assignment({term, period})

  @doc "Resolve a full period name, ignoring case and surrounding whitespace."
  def period_from_string(name), do: EFS.Native.term_period_from_string({name})

  @doc "Return the full period name. EFS.period_none() yields \"NONE\"."
  def period_to_s(period), do: EFS.Native.term_period_to_s({period})

  @doc "Return the full period name. EFS.period_none() yields \"None\"."
  def period_to_string(period), do: EFS.Native.term_period_to_string({period})

  @doc "Return a term with the period and step of the second argument."
  def replace(term, other), do: EFS.Native.term_replace({term, other})

  @doc "Compare civil periods. The monthly rule compares month numbers across years. Use EFS.DateTime.same_period when the year must also match."
  def same_period(first, last, period), do: EFS.Native.term_same_period({first, last, period})

  @doc "Change the unit without rescaling the step. Return the updated term."
  def set_period(term, period), do: EFS.Native.term_set_period({term, period})

  @doc "Set the signed number of units without changing the period. Return the updated term."
  def set_step(term, step), do: EFS.Native.term_set_step({term, step})

  @doc "Return the signed count of units."
  def step(term), do: EFS.Native.term_step({term})

  @doc "Set the signed number of units without changing the period. Return the updated term."
  def step_assignment(term, step), do: EFS.Native.term_step_assignment({term, step})

  @doc "Format the term as a three-character code. Negative counts, counts above 99 and unrepresentable periods raise EFS.Error."
  def to_s(term), do: EFS.Native.term_to_s({term})

  @doc "Serialize a term using the native stream insertion operator. The returned code can be read by EFS.Term.from_stream."
  def to_stream(term), do: EFS.Native.term_to_stream({term})

  @doc "Format the term as a three-character code. Negative counts, counts above 99 and unrepresentable periods raise EFS.Error."
  def to_string(term), do: EFS.Native.term_to_string({term})

  @doc "Express the term in nominal years, using 365.242 days or 52 weeks per year."
  def years(term), do: EFS.Native.term_years({term})
end

defmodule EFS.DateTime do
  @moduledoc """
  Packed integer timestamps and civil date arithmetic.

  The low 47 bits store nanoseconds since midnight. The upper bits store the
  one-based day number. Day 1 is 1900-01-01. The last date is 2258-11-10.
  """

  for {key, value} <- EFS.Native.constants(),
      "datetime_" <> name <- [Atom.to_string(key)] do
    @doc "Native constant #{name}."
    def unquote(String.to_atom(String.downcase(name)))(), do: unquote(value)
  end

  @doc "Add calendar days and preserve the clock time."
  def add_days(stamp, days), do: EFS.Native.datetime_add_days({stamp, days})

  @doc "Shift by a signed number of hours across midnight. Each civil day has 24 hours."
  def add_hours(stamp, hours), do: EFS.Native.datetime_add_hours({stamp, hours})

  @doc "Shift by signed microseconds, preserving any remaining nanoseconds."
  def add_microseconds(stamp, microseconds),
    do: EFS.Native.datetime_add_microseconds({stamp, microseconds})

  @doc "Shift by signed nanoseconds, carrying across midnight."
  def add_nanoseconds(stamp, nanoseconds),
    do: EFS.Native.datetime_add_nanoseconds({stamp, nanoseconds})

  @doc "Shift by a signed number of milliseconds across midnight. Each civil day has 24 hours."
  def add_milliseconds(stamp, milliseconds),
    do: EFS.Native.datetime_add_milliseconds({stamp, milliseconds})

  @doc "Shift by a signed number of minutes across midnight. Each civil day has 24 hours."
  def add_minutes(stamp, minutes), do: EFS.Native.datetime_add_minutes({stamp, minutes})

  @doc "Add months and preserve the clock time. Optional targeting selects a weekday or day of month."
  def add_months(stamp, months), do: EFS.Native.datetime_add_months({stamp, months})

  @doc "Add months and preserve the clock time. Optional targeting selects a weekday or day of month."
  def add_months(stamp, months, target),
    do: EFS.Native.datetime_add_months({stamp, months, target})

  @doc "Add months and preserve the clock time. Optional targeting selects a weekday or day of month."
  def add_months(stamp, months, target, nearest),
    do: EFS.Native.datetime_add_months({stamp, months, target, nearest})

  @doc "Shift by a signed number of seconds across midnight. Each civil day has 24 hours."
  def add_seconds(stamp, seconds), do: EFS.Native.datetime_add_seconds({stamp, seconds})

  @doc "Shift by a calendar interval."
  def add_term(stamp, term), do: EFS.Native.datetime_add_term({stamp, term})

  @doc "Shift by a calendar interval."
  def add_term(stamp, term, times), do: EFS.Native.datetime_add_term({stamp, term, times})

  @doc "Shift by a calendar interval."
  def add_term(stamp, term, times, target, nearest),
    do: EFS.Native.datetime_add_term({stamp, term, times, target, nearest})

  @doc "Add weeks and preserve the clock time. Optional targeting selects a weekday or day of month."
  def add_weeks(stamp, weeks), do: EFS.Native.datetime_add_weeks({stamp, weeks})

  @doc "Add weeks and preserve the clock time. Optional targeting selects a weekday or day of month."
  def add_weeks(stamp, weeks, target), do: EFS.Native.datetime_add_weeks({stamp, weeks, target})

  @doc "Add weeks and preserve the clock time. Optional targeting selects a weekday or day of month."
  def add_weeks(stamp, weeks, target, nearest),
    do: EFS.Native.datetime_add_weeks({stamp, weeks, target, nearest})

  @doc "Add years and preserve the clock time. Optional targeting selects a weekday or day of month."
  def add_years(stamp, years), do: EFS.Native.datetime_add_years({stamp, years})

  @doc "Add years and preserve the clock time. Optional targeting selects a weekday or day of month."
  def add_years(stamp, years, target), do: EFS.Native.datetime_add_years({stamp, years, target})

  @doc "Add years and preserve the clock time. Optional targeting selects a weekday or day of month."
  def add_years(stamp, years, target, nearest),
    do: EFS.Native.datetime_add_years({stamp, years, target, nearest})

  @doc "Expand 0 through 50 into 2000 through 2050 and 51 through 99 into 1951 through 1999."
  def big_year(year), do: EFS.Native.datetime_big_year({year})

  @doc "Parse text or construct midnight from civil fields or an eight-digit integer. A single integer at least MIN_DATETIME selects the packed timestamp overload and returns its one-based day number. Pass false for check to return zero on invalid fields."
  def date(value), do: EFS.Native.datetime_date({value})

  @doc "Parse text or construct midnight from civil fields or an eight-digit integer. A single integer at least MIN_DATETIME selects the packed timestamp overload and returns its one-based day number. Pass false for check to return zero on invalid fields."
  def date(yyyymmdd, check), do: EFS.Native.datetime_date({yyyymmdd, check})

  @doc "Parse text or construct midnight from civil fields or an eight-digit integer. A single integer at least MIN_DATETIME selects the packed timestamp overload and returns its one-based day number. Pass false for check to return zero on invalid fields."
  def date(year, month, day), do: EFS.Native.datetime_date({year, month, day})

  @doc "Parse text or construct midnight from civil fields or an eight-digit integer. A single integer at least MIN_DATETIME selects the packed timestamp overload and returns its one-based day number. Pass false for check to return zero on invalid fields."
  def date(year, month, day, check), do: EFS.Native.datetime_date({year, month, day, check})

  @doc "Return the day of the month starting at one."
  def day(stamp), do: EFS.Native.datetime_day({stamp})

  @doc "Extract the one-based day count since 1900-01-01 without validating the timestamp."
  def day_number(stamp), do: EFS.Native.datetime_day_number({stamp})

  @doc "Return the one-based calendar day within its month."
  def day_of_month(stamp), do: EFS.Native.datetime_day_of_month({stamp})

  @doc "Look up a weekday by the first three letters of its English name. An unknown name returns zero."
  def day_of_week(text), do: EFS.Native.datetime_day_of_week({text})

  @doc "Return the English name for a Sunday-based weekday number. An invalid number yields \"Unknown\"."
  def day_of_week_name(weekday), do: EFS.Native.datetime_day_of_week_name({weekday})

  @doc "Return the uppercase English name for a Sunday-based weekday number. An invalid number yields \"Unknown\"."
  def day_of_week_name_upper(weekday), do: EFS.Native.datetime_day_of_week_name_upper({weekday})

  @doc "Return the three-letter English abbreviation for a Sunday-based weekday number. An invalid number yields \"NaD\"."
  def day_of_week_short_name(weekday), do: EFS.Native.datetime_day_of_week_short_name({weekday})

  @doc "Return the ordinal day within the year. January 1 is day one."
  def day_of_year(stamp), do: EFS.Native.datetime_day_of_year({stamp})

  @doc "Return the ordinal day within the year. January 1 is day one."
  def day_of_year(year, month, day), do: EFS.Native.datetime_day_of_year({year, month, day})

  @doc "Count the signed difference between civil day numbers. Time fields are ignored."
  def days_between(first, last), do: EFS.Native.datetime_days_between({first, last})

  @doc "Return the number of days in a month, accounting for leap years. Invalid months raise EFS.Error."
  def days_in_month(stamp), do: EFS.Native.datetime_days_in_month({stamp})

  @doc "Return the number of days in a month, accounting for leap years. Invalid months raise EFS.Error."
  def days_in_month(year, month), do: EFS.Native.datetime_days_in_month({year, month})

  @doc "Return the one-based day of the year for Easter Monday. Calendar years outside 1900 through 2099 raise EFS.Error."
  def easter_monday(year), do: EFS.Native.datetime_easter_monday({year})

  @doc "Move to the first calendar day of the same month, preserving the time of day."
  def first_date_in_month(stamp), do: EFS.Native.datetime_first_date_in_month({stamp})

  @doc "Parse a date or timestamp using the same rules as parse. A missing time means midnight."
  def from_string(text), do: EFS.Native.datetime_from_string({text})

  @doc "Convert a decimal YYYYMMDD integer to a packed timestamp at midnight. Invalid dates raise EFS.Error when checked and return zero otherwise."
  def from_yyyymmdd(yyyymmdd), do: EFS.Native.datetime_from_yyyymmdd({yyyymmdd})

  @doc "Convert a decimal YYYYMMDD integer to a packed timestamp at midnight. Invalid dates raise EFS.Error when checked and return zero otherwise."
  def from_yyyymmdd(yyyymmdd, check), do: EFS.Native.datetime_from_yyyymmdd({yyyymmdd, check})

  @doc "Return year, month, day, hour, minute, second and nanosecond in order."
  def get_ns(stamp), do: EFS.Native.datetime_get_ns({stamp})

  @doc "Return year, month, day, hour, minute, second and millisecond in order. Choose 3 for just the civil date or 7 for all fields. Other field counts raise ArgumentError."
  def get(stamp), do: EFS.Native.datetime_get({stamp})

  @doc "Return year, month, day, hour, minute, second and millisecond in order. Choose 3 for just the civil date or 7 for all fields. Other field counts raise ArgumentError."
  def get(stamp, fields), do: EFS.Native.datetime_get({stamp, fields})

  @doc "Return the calendar year, month and day, ignoring any time fields."
  def get_ymd(stamp), do: EFS.Native.datetime_get_ymd({stamp})

  @doc "Return the hour on the 24-hour clock."
  def hour(stamp), do: EFS.Native.datetime_hour({stamp})

  @doc "Check whether a day exists in the given month and year."
  def is_day_in_month(year, month, day),
    do: EFS.Native.datetime_is_day_in_month({year, month, day})

  @doc "Check whether the day is the final day of February for that year."
  def is_end_of_february(year, month, day),
    do: EFS.Native.datetime_is_end_of_february({year, month, day})

  @doc "Apply the Gregorian leap-year rule, including the century exception."
  def is_leap_year(year), do: EFS.Native.datetime_is_leap_year({year})

  @doc "Check the year, month and day or validate a packed timestamp including its time fields."
  def is_valid_date(stamp), do: EFS.Native.datetime_is_valid_date({stamp})

  @doc "Check the year, month and day or validate a packed timestamp including its time fields."
  def is_valid_date(year, month, day), do: EFS.Native.datetime_is_valid_date({year, month, day})

  @doc "Check for Monday through Friday."
  def is_week_day(stamp), do: EFS.Native.datetime_is_week_day({stamp})

  @doc "Check whether the date falls on Saturday or Sunday."
  def is_weekend(stamp), do: EFS.Native.datetime_is_weekend({stamp})

  @doc "Move to the last calendar day of the same month, preserving the time of day."
  def last_date_in_month(stamp), do: EFS.Native.datetime_last_date_in_month({stamp})

  @doc "Reduce years 1951 through 2050 to two digits. Other years pass through unchanged."
  def little_year(year), do: EFS.Native.datetime_little_year({year})

  # Generated by bindings/generate_time.py for dates
  @doc "Return the one-based civil day with its fraction. Set split to true for [day, nanoseconds since midnight]."
  def fractional_day_of_year(stamp), do: EFS.Native.datetime_fractional_day_of_year({stamp})
  def fractional_day_of_year(stamp, split), do: EFS.Native.datetime_fractional_day_of_year({stamp, split})

  @doc "Pack a year and an ordinal given as a number or [day, nanoseconds since midnight]."
  def from_fractional_day_of_year(year, ordinal), do: EFS.Native.datetime_from_fractional_day_of_year({year, ordinal})

  @doc "Read YYDDD.dddddddd or columns 19 through 32 of a first TLE line into a UTC timestamp. Years span 1957 through 2056."
  def parse_tle_epoch(text), do: EFS.Native.datetime_parse_tle_epoch({text})

  @doc "Round a UTC calendar timestamp to the nearest TLE tick of 864 microseconds."
  def format_tle_epoch(stamp), do: EFS.Native.datetime_format_tle_epoch({stamp})
  # End generated dates

  @doc "Build a timestamp with a fractional second from 0 to 999,999,999 nanoseconds."
  def make_ns(year, month, day, hour, minute, second, nanosecond),
    do: EFS.Native.datetime_make_ns({year, month, day, hour, minute, second, nanosecond})

  @doc "Build a packed timestamp. Hours run from 0 to 23 and milliseconds from 0 to 999. Invalid fields raise EFS.Error unless check is false, which returns zero. The text form uses parse."
  def make(text), do: EFS.Native.datetime_make({text})

  @doc "Build a packed timestamp. Hours run from 0 to 23 and milliseconds from 0 to 999. Invalid fields raise EFS.Error unless check is false, which returns zero. The text form uses parse."
  def make(year, month, day), do: EFS.Native.datetime_make({year, month, day})

  @doc "Build a packed timestamp. Hours run from 0 to 23 and milliseconds from 0 to 999. Invalid fields raise EFS.Error unless check is false, which returns zero. The text form uses parse."
  def make(year, month, day, hour), do: EFS.Native.datetime_make({year, month, day, hour})

  @doc "Build a packed timestamp. Hours run from 0 to 23 and milliseconds from 0 to 999. Invalid fields raise EFS.Error unless check is false, which returns zero. The text form uses parse."
  def make(year, month, day, hour, minute),
    do: EFS.Native.datetime_make({year, month, day, hour, minute})

  @doc "Build a packed timestamp. Hours run from 0 to 23 and milliseconds from 0 to 999. Invalid fields raise EFS.Error unless check is false, which returns zero. The text form uses parse."
  def make(year, month, day, hour, minute, second),
    do: EFS.Native.datetime_make({year, month, day, hour, minute, second})

  @doc "Build a packed timestamp. Hours run from 0 to 23 and milliseconds from 0 to 999. Invalid fields raise EFS.Error unless check is false, which returns zero. The text form uses parse."
  def make(year, month, day, hour, minute, second, millisecond),
    do: EFS.Native.datetime_make({year, month, day, hour, minute, second, millisecond})

  @doc "Build a packed timestamp. Hours run from 0 to 23 and milliseconds from 0 to 999. Invalid fields raise EFS.Error unless check is false, which returns zero. The text form uses parse."
  def make(year, month, day, hour, minute, second, millisecond, check),
    do: EFS.Native.datetime_make({year, month, day, hour, minute, second, millisecond, check})

  @doc "Return whole microseconds within the second, from 0 to 999,999."
  def microsecond(stamp), do: EFS.Native.datetime_microsecond({stamp})

  @doc "Return nanoseconds within the second, from 0 to 999,999,999."
  def nanosecond(stamp), do: EFS.Native.datetime_nanosecond({stamp})

  @doc "Return the millisecond within the current second."
  def millisecond(stamp), do: EFS.Native.datetime_millisecond({stamp})

  @doc "Return the minute within the current hour."
  def minute(stamp), do: EFS.Native.datetime_minute({stamp})

  @doc "Return the month number, from 1 through 12."
  def month(stamp), do: EFS.Native.datetime_month({stamp})

  @doc "Return the length of a month from 1 through 12 given the leap-year flag."
  def month_length(month, leap), do: EFS.Native.datetime_month_length({month, leap})

  @doc "Count complete days from January 1 to the start of a month from 1 through 12."
  def month_offset(month, leap), do: EFS.Native.datetime_month_offset({month, leap})

  @doc "Count days in a forward interval, skipping any February 29 after the start through the end date."
  def non_leap_days(first, last), do: EFS.Native.datetime_non_leap_days({first, last})

  @doc "Read local date and time at system clock resolution. Packed timestamps do not store a time zone."
  def now(), do: EFS.Native.datetime_now({})

  @doc "Parse a compact or hyphenated date, a named month, a numeric date with slashes or dots, or a timestamp with 3, 6 or 9 fractional digits. Ambiguous slash dates use the month first. Invalid input raises EFS.Error."
  def parse(text), do: EFS.Native.datetime_parse({text})

  @doc "Compare civil periods, ignoring time. Weeks start on Sunday. Monthly comparisons include the year. Quarterly and semiannual comparisons allow spans up to three and six months respectively."
  def same_period(first, last, period), do: EFS.Native.datetime_same_period({first, last, period})

  @doc "Return the whole second within the current minute."
  def second(stamp), do: EFS.Native.datetime_second({stamp})

  @doc "Construct midnight from civil fields. Invalid dates raise EFS.Error or return zero when checking is disabled."
  def set_ymd(year, month, day), do: EFS.Native.datetime_set_ymd({year, month, day})

  @doc "Construct midnight from civil fields. Invalid dates raise EFS.Error or return zero when checking is disabled."
  def set_ymd(year, month, day, check), do: EFS.Native.datetime_set_ymd({year, month, day, check})

  @doc "Preserve the civil date and clear all time fields."
  def start_of_day(stamp), do: EFS.Native.datetime_start_of_day({stamp})

  @doc "Subtract calendar days and preserve the clock time."
  def sub_days(stamp, days), do: EFS.Native.datetime_sub_days({stamp, days})

  @doc "Subtract months and preserve the clock time. Optional targeting selects a weekday or day of month."
  def sub_months(stamp, months), do: EFS.Native.datetime_sub_months({stamp, months})

  @doc "Subtract months and preserve the clock time. Optional targeting selects a weekday or day of month."
  def sub_months(stamp, months, target),
    do: EFS.Native.datetime_sub_months({stamp, months, target})

  @doc "Subtract months and preserve the clock time. Optional targeting selects a weekday or day of month."
  def sub_months(stamp, months, target, nearest),
    do: EFS.Native.datetime_sub_months({stamp, months, target, nearest})

  @doc "Subtract weeks and preserve the clock time. Optional targeting selects a weekday or day of month."
  def sub_weeks(stamp, weeks), do: EFS.Native.datetime_sub_weeks({stamp, weeks})

  @doc "Subtract weeks and preserve the clock time. Optional targeting selects a weekday or day of month."
  def sub_weeks(stamp, weeks, target), do: EFS.Native.datetime_sub_weeks({stamp, weeks, target})

  @doc "Subtract weeks and preserve the clock time. Optional targeting selects a weekday or day of month."
  def sub_weeks(stamp, weeks, target, nearest),
    do: EFS.Native.datetime_sub_weeks({stamp, weeks, target, nearest})

  @doc "Subtract years and preserve the clock time. Optional targeting selects a weekday or day of month."
  def sub_years(stamp, years), do: EFS.Native.datetime_sub_years({stamp, years})

  @doc "Subtract years and preserve the clock time. Optional targeting selects a weekday or day of month."
  def sub_years(stamp, years, target), do: EFS.Native.datetime_sub_years({stamp, years, target})

  @doc "Subtract years and preserve the clock time. Optional targeting selects a weekday or day of month."
  def sub_years(stamp, years, target, nearest),
    do: EFS.Native.datetime_sub_years({stamp, years, target, nearest})

  @doc "Move to the third Wednesday of the same month, preserving the time of day."
  def third_wednesday_of_month(stamp), do: EFS.Native.datetime_third_wednesday_of_month({stamp})

  @doc "Return whole milliseconds since midnight without checking the timestamp."
  def time(stamp), do: EFS.Native.datetime_time({stamp})

  @doc "Format midnight as YYYYMMDD and other times with 3, 6 or 9 fractional digits. Use EFS.format_european() to select a style. Invalid timestamps yield \"InvalidDay\". With no arguments Elixir returns the module name."
  def to_s(), do: "EFS.DateTime"

  @doc "Format midnight as YYYYMMDD and other times with 3, 6 or 9 fractional digits. Use EFS.format_european() to select a style. Invalid timestamps yield \"InvalidDay\". With no arguments Elixir returns the module name."
  def to_s(stamp), do: EFS.Native.datetime_to_s({stamp})

  @doc "Format midnight as YYYYMMDD and other times with 3, 6 or 9 fractional digits. Use EFS.format_european() to select a style. Invalid timestamps yield \"InvalidDay\". With no arguments Elixir returns the module name."
  def to_s(stamp, format), do: EFS.Native.datetime_to_s({stamp, format})

  @doc "Format just the date. Pass EFS.DateTime.format_finnish() for a different style. Invalid timestamps yield \"InvalidDay\"."
  def to_string(stamp), do: EFS.Native.datetime_to_string({stamp})

  @doc "Format just the date. Pass EFS.DateTime.format_finnish() for a different style. Invalid timestamps yield \"InvalidDay\"."
  def to_string(stamp, format), do: EFS.Native.datetime_to_string({stamp, format})

  @doc "Return the year, month and day as one YYYYMMDD integer. The time of day is discarded."
  def to_yyyymmdd(stamp), do: EFS.Native.datetime_to_yyyymmdd({stamp})

  @doc "Read the local civil date at midnight. The date depends on the system clock and local time zone."
  def today(), do: EFS.Native.datetime_today({})

  @doc "Return the Sunday-based weekday number for a valid timestamp."
  def week_day(stamp), do: EFS.Native.datetime_week_day({stamp})

  @doc "Return the weekday number, with EFS.sunday() equal to 1 and EFS.saturday() equal to 7."
  def weekday(stamp), do: EFS.Native.datetime_weekday({stamp})

  @doc "Return the calendar year."
  def year(stamp), do: EFS.Native.datetime_year({stamp})

  @doc "Count complete days before January 1 of the given year, starting at 1900-01-01. Supported years run from 1900 to 2258."
  def year_offset(year), do: EFS.Native.datetime_year_offset({year})
end

defmodule EFS.DateTime.Gregorian do
  @moduledoc "Checked access to Gregorian calendar primitives."

  for {key, value} <- EFS.Native.constants(),
      "gregorian_" <> name <- [Atom.to_string(key)] do
    @doc "Native constant #{name}."
    def unquote(String.to_atom(String.downcase(name)))(), do: unquote(value)
  end

  @doc "Count complete days before January 1 of the given year, starting at 1900-01-01. Supported years run from 1900 to 2258."
  def days_before_year(year), do: EFS.Native.gregorian_days_before_year({year})

  @doc "Extract the year, month, day and one-based day of year. Elixir validates the timestamp before calling the unchecked C++ helper."
  def decode_unchecked(stamp), do: EFS.Native.gregorian_decode_unchecked({stamp})

  @doc "Convert a decoded list of year, month, day and ordinal to a decimal YYYYMMDD integer. The date comes from the first three fields."
  def encode_yyyymmdd(fields), do: EFS.Native.gregorian_encode_yyyymmdd({fields})

  @doc "Apply the Gregorian divisibility rules to a year."
  def leap(year), do: EFS.Native.gregorian_leap({year})

  @doc "Pack a valid date at midnight. The Elixir binding checks the fields before invoking the native helper."
  def midnight(year, month, day), do: EFS.Native.gregorian_midnight({year, month, day})

  @doc "Return the length of a month from 1 through 12 given the leap-year flag."
  def month_length(month, leap), do: EFS.Native.gregorian_month_length({month, leap})

  @doc "Count complete days from January 1 to the start of a month from 1 through 12."
  def month_start(month, leap), do: EFS.Native.gregorian_month_start({month, leap})

  @doc "Return nil for a valid timestamp. An invalid packed value raises EFS.Error."
  def require_valid(stamp), do: EFS.Native.gregorian_require_valid({stamp})

  @doc "Shift by whole days while preserving time. Return zero if the input or result is outside the timestamp range."
  def shift_days(stamp, days), do: EFS.Native.gregorian_shift_days({stamp, days})

  @doc "Shift by months, clamping the day to month end. Return the timestamp and the zero-based month index since January of year zero. Failure returns [0, -1]."
  def shift_months(stamp, months), do: EFS.Native.gregorian_shift_months({stamp, months})

  @doc "Pack a date at midnight or return EFS.DateTime.invalid_datetime() for invalid fields."
  def try_midnight(year, month, day), do: EFS.Native.gregorian_try_midnight({year, month, day})

  @doc "Check both the supported day range and the nanoseconds since midnight."
  def valid_timestamp(stamp), do: EFS.Native.gregorian_valid_timestamp({stamp})

  @doc "Extract the weekday number with Sunday equal to one. Elixir validates the timestamp before calling the unchecked C++ helper."
  def weekday_unchecked(stamp), do: EFS.Native.gregorian_weekday_unchecked({stamp})

  @doc "Extract the calendar year. Elixir validates the timestamp before calling the unchecked C++ helper."
  def year_unchecked(stamp), do: EFS.Native.gregorian_year_unchecked({stamp})
end

# Generated by bindings/generate_time.py for time scales
defmodule EFS.DateTime.TimeScale do
  @moduledoc "Native DateTime.TimeScale calculations with EFS."
  @doc "Resolve a scale identifier or alias to its canonical string."
  def scale_from_string(name), do: EFS.Native.timescale_scale_from_string({name})

  @doc "Return the canonical time scale name."
  def scale_name(scale), do: EFS.Native.timescale_scale_name({scale})

  @doc "Construct an epoch with scale, integer stamp and leap_second fields. Omitted time fields default to zero."
  def make(scale, year, month, day), do: EFS.Native.timescale_make({scale, year, month, day})
  def make(scale, year, month, day, hour), do: EFS.Native.timescale_make({scale, year, month, day, hour})
  def make(scale, year, month, day, hour, minute), do: EFS.Native.timescale_make({scale, year, month, day, hour, minute})
  def make(scale, year, month, day, hour, minute, second), do: EFS.Native.timescale_make({scale, year, month, day, hour, minute, second})
  def make(scale, year, month, day, hour, minute, second, nanosecond), do: EFS.Native.timescale_make({scale, year, month, day, hour, minute, second, nanosecond})
  def make(scale, year, month, day, hour, minute, second, nanosecond, context), do: EFS.Native.timescale_make({scale, year, month, day, hour, minute, second, nanosecond, context})

  @doc "Parse calendar text into a scale-tagged epoch. UTC leap seconds preserve their label."
  def parse(scale, text), do: EFS.Native.timescale_parse({scale, text})
  def parse(scale, text, context), do: EFS.Native.timescale_parse({scale, text, context})

  @doc "Format an epoch with all nine fractional digits and a Z suffix for UTC."
  def to_s(epoch), do: EFS.Native.timescale_to_s({epoch})
  def to_s(epoch, context), do: EFS.Native.timescale_to_s({epoch, context})

  @doc "Convert the instant to another clock. UT1 requires a context with dated DUT1 in seconds."
  def convert(epoch, target), do: EFS.Native.timescale_convert({epoch, target})
  def convert(epoch, target, context), do: EFS.Native.timescale_convert({epoch, target, context})

  @doc "Return elapsed SI time as [floor seconds, nanosecond remainder]. An optional fourth argument supplies a distinct end context."
  def elapsed(start_epoch, end_epoch), do: EFS.Native.timescale_elapsed({start_epoch, end_epoch})
  def elapsed(start_epoch, end_epoch, context), do: EFS.Native.timescale_elapsed({start_epoch, end_epoch, context})
  def elapsed(start_epoch, end_epoch, context, end_context), do: EFS.Native.timescale_elapsed({start_epoch, end_epoch, context, end_context})

  @doc "Return the atomic offset in seconds, including historical fractional drift."
  def tai_minus_utc(utc), do: EFS.Native.timescale_tai_minus_utc({utc})
  def tai_minus_utc(utc, context), do: EFS.Native.timescale_tai_minus_utc({utc, context})

  @doc "Return DUT1 in seconds using the dated correction or daily interpolation."
  def ut1_minus_utc(utc, context), do: EFS.Native.timescale_ut1_minus_utc({utc, context})

  @doc "Return terrestrial time minus Earth rotation time in seconds. Supply dated DUT1."
  def tt_minus_ut1(utc), do: EFS.Native.timescale_tt_minus_ut1({utc})
  def tt_minus_ut1(utc, context), do: EFS.Native.timescale_tt_minus_ut1({utc, context})

  @doc "Return labeled seconds since midnight, including a possible UTC leap second."
  def seconds_of_day(epoch), do: EFS.Native.timescale_seconds_of_day({epoch})
  def seconds_of_day(epoch, context), do: EFS.Native.timescale_seconds_of_day({epoch, context})

  @doc "Return the length of this UTC date in labeled seconds."
  def utc_day_length(utc), do: EFS.Native.timescale_utc_day_length({utc})
  def utc_day_length(utc, context), do: EFS.Native.timescale_utc_day_length({utc, context})

  @doc "Return a split Julian date with scale, origin, integer day and fraction. Origin defaults to JD and may be MJD."
  def julian_date(epoch), do: EFS.Native.timescale_julian_date({epoch})
  def julian_date(epoch, origin), do: EFS.Native.timescale_julian_date({epoch, origin})
  def julian_date(epoch, origin, context), do: EFS.Native.timescale_julian_date({epoch, origin, context})

  @doc "Decode the split Julian date returned by julian_date without changing clocks."
  def from_julian_date(date), do: EFS.Native.timescale_from_julian_date({date})
  def from_julian_date(date, context), do: EFS.Native.timescale_from_julian_date({date, context})

  @doc "Compute Julian centuries of 36525 days from JD 2451545 in the given scale."
  def julian_centuries(epoch), do: EFS.Native.timescale_julian_centuries({epoch})
  def julian_centuries(epoch, context), do: EFS.Native.timescale_julian_centuries({epoch, context})

  @doc "Measure SI seconds since noon TT on January 1, 2000. Pass true for split to get [floor seconds, nanosecond remainder]."
  def seconds_since_j2000(epoch), do: EFS.Native.timescale_seconds_since_j2000({epoch})
  def seconds_since_j2000(epoch, context), do: EFS.Native.timescale_seconds_since_j2000({epoch, context})
  def seconds_since_j2000(epoch, context, split), do: EFS.Native.timescale_seconds_since_j2000({epoch, context, split})

  @doc "Decode signed seconds or [floor seconds, nanosecond remainder] from J2000. The target defaults to TT."
  def from_seconds_since_j2000(seconds), do: EFS.Native.timescale_from_seconds_since_j2000({seconds})
  def from_seconds_since_j2000(seconds, target), do: EFS.Native.timescale_from_seconds_since_j2000({seconds, target})
  def from_seconds_since_j2000(seconds, target, context), do: EFS.Native.timescale_from_seconds_since_j2000({seconds, target, context})

  @doc "Return [full GPS week, nanoseconds of week] without ten-bit truncation."
  def gps_week(epoch), do: EFS.Native.timescale_gps_week({epoch})
  def gps_week(epoch, context), do: EFS.Native.timescale_gps_week({epoch, context})

  @doc "Decode a pair of full GPS week and nanoseconds of week into a GPS epoch."
  def from_gps_week(week), do: EFS.Native.timescale_from_gps_week({week})

  @doc "Evaluate geocentric TDB minus TT in seconds at a TT epoch."
  def tdb_minus_tt(tt), do: EFS.Native.timescale_tdb_minus_tt({tt})
end
# End generated time scales
