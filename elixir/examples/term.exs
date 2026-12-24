# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : term.exs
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

# Example term_add_term
# Apply a signed multiple of a term. Daily terms count calendar days. The target selects a
# weekday or day of month and zero disables targeting.

start = EFS.DateTime.date(20240115)
quarter = EFS.Term.new("M03")
IO.puts(EFS.DateTime.to_s(EFS.Term.add_term(start, quarter)))  # => 20240415
IO.puts(EFS.DateTime.to_s(EFS.Term.add_term(start, quarter, 2)))  # => 20240715
IO.puts(EFS.DateTime.to_s(EFS.Term.add_term(start, quarter, 1, 31, false)))  # => 20240430

# Example term_checked_term_offset
# Check that a signed 64-bit offset fits a native 32-bit step. Excessive offsets raise
# EFS.Error.

IO.puts(EFS.Term.checked_term_offset(-12))  # => -12
try do
  EFS.Term.checked_term_offset(Integer.pow(2, 31))
rescue
  error in EFS.Error ->
    IO.puts(EFS.Error.why(error))  # => ERROR: Term offset out of bounds
end

# Example term_frequency
# Divide the nominal units per year by the signed step. A zero step gives zero.

term = EFS.Term.new("M03")
IO.puts(EFS.Term.frequency(term))  # => 4.0

# Example term_from_dates
# Return a monthly term when day numbers match and a daily term otherwise. Identical dates
# produce M00.

first = EFS.DateTime.date(20240115)
last = EFS.DateTime.date(20250115)
IO.puts(EFS.Term.to_s(EFS.Term.from_dates(first, last)))  # => M12
IO.puts(EFS.Term.to_s(EFS.Term.from_dates(first, first)))  # => M00

# Example term_from_stream
# Read the first whitespace-delimited term code using the native stream extractor. Missing or
# invalid tokens raise EFS.Error.

term = EFS.Term.from_stream("  M03 Y10")
IO.puts(EFS.Term.to_s(term))  # => M03

# Example term_from_string
# Parse an uppercase period and exactly two ASCII digits. Z00 denotes the explicit zero period.
# Signs and spaces raise EFS.Error.

term = EFS.Term.from_string("M03")
IO.puts(EFS.Term.period(term) == EFS.period_monthly())  # => true
IO.puts(EFS.Term.step(term))  # => 3

# Example term_from_string_positive_step
# Parse an uppercase period and exactly two ASCII digits. Z00 denotes the explicit zero period.
# Signs and spaces raise EFS.Error.

term = EFS.Term.from_string_positive_step("M03")
IO.puts(EFS.Term.period(term) == EFS.period_monthly())  # => true
IO.puts(EFS.Term.step(term))  # => 3

# Example term_get_frequency
# Divide the nominal units per year by the signed step. A zero step gives zero.

term = EFS.Term.new("M03")
IO.puts(EFS.Term.get_frequency(term))  # => 4.0

# Example term_get_period
# Return the stored period code.

term = EFS.Term.new("M03")
IO.puts(EFS.Term.get_period(term) == EFS.period_monthly())  # => true

# Example term_get_step
# Return the signed count of units.

term = EFS.Term.new("M03")
IO.puts(EFS.Term.get_step(term))  # => 3

# Example term_get_years
# Express the term in nominal years, using 365.242 days or 52 weeks per year.

term = EFS.Term.new("M03")
IO.puts(EFS.Term.get_years(term))  # => 0.25

# Example term_infer_from_dates
# Infer years, half years or months when the day numbers match and days otherwise. Equal dates
# produce Z00.

first = EFS.DateTime.date(20240115)
last = EFS.DateTime.date(20250115)
IO.puts(EFS.Term.to_s(EFS.Term.infer_from_dates(first, last)))  # => Y01
IO.puts(EFS.Term.to_s(EFS.Term.infer_from_dates(first, first)))  # => Z00

# Example term_initialize_copy
# Copy the period and step into an independent term.

original = EFS.Term.new("M03")
copy = EFS.Term.initialize_copy(original)
copy = EFS.Term.step_assignment(copy, 6)
IO.puts(EFS.Term.to_s(original))  # => M03
IO.puts(EFS.Term.to_s(copy))  # => M06

# Example term_is_daily
# Test whether the term is measured in days. The step does not affect the result.

term = EFS.Term.new("D07")
IO.puts(EFS.Term.is_daily(term))  # => true

# Example term_is_monthly
# Test whether the term is measured in months. The step does not affect the result.

term = EFS.Term.new("M03")
IO.puts(EFS.Term.is_monthly(term))  # => true

# Example term_is_negative
# Test whether the term has a negative step.

term = EFS.Term.new(EFS.period_monthly(), -3)
IO.puts(EFS.Term.is_negative(term))  # => true

# Example term_is_quarterly
# Test whether the term is measured in quarters. The step does not affect the result.

term = EFS.Term.new("Q01")
IO.puts(EFS.Term.is_quarterly(term))  # => true

# Example term_is_semi_annual
# Test whether the term is measured in half years. The step does not affect the result.

term = EFS.Term.new("S01")
IO.puts(EFS.Term.is_semi_annual(term))  # => true

# Example term_is_weekly
# Test whether the term is measured in weeks. The step does not affect the result.

term = EFS.Term.new("W02")
IO.puts(EFS.Term.is_weekly(term))  # => true

# Example term_is_yearly
# Test whether the term is measured in years. The step does not affect the result.

term = EFS.Term.new("Y10")
IO.puts(EFS.Term.is_yearly(term))  # => true

# Example term_is_zero
# Test for the explicit Z00 period. A daily term with a zero step still has daily units.

term = EFS.Term.new("Z00")
IO.puts(EFS.Term.is_zero(term))  # => true
IO.puts(EFS.Term.is_zero(EFS.Term.new("D00")))  # => false

# Example term_new
# Construct terms from a code, a period and step, or another term.

IO.puts(EFS.Term.to_s(EFS.Term.new()))  # => D00
term = EFS.Term.new("M03")
IO.puts(EFS.Term.step(term))  # => 3
IO.puts(EFS.Term.step(EFS.Term.new(EFS.period_weekly(), -2)))  # => -2
IO.puts(EFS.Term.to_s(EFS.Term.new(term)))  # => M03

# Example term_period
# Return the stored period code.

term = EFS.Term.new("M03")
IO.puts(EFS.Term.period(term) == EFS.period_monthly())  # => true

# Example term_period_assignment
# Change the unit without rescaling the step. Return the updated term.

term = EFS.Term.new("M03")
term = EFS.Term.period_assignment(term, EFS.period_weekly())
IO.puts(EFS.Term.to_s(term))  # => W03

# Example term_period_from_string
# Resolve a full period name, ignoring case and surrounding whitespace.

IO.puts(EFS.Term.period_from_string("monthly") == EFS.period_monthly())  # => true

# Example term_period_to_s
# Return the full period name. EFS.period_none() yields "NONE".

IO.puts(EFS.Term.period_to_s(EFS.period_monthly()))  # => Monthly
IO.puts(EFS.Term.period_to_s(EFS.period_none()))  # => NONE

# Example term_period_to_string
# Return the full period name. EFS.period_none() yields "None".

IO.puts(EFS.Term.period_to_string(EFS.period_monthly()))  # => Monthly
IO.puts(EFS.Term.period_to_string(EFS.period_none()))  # => None

# Example term_replace
# Return a new term containing the period and step of another term.

term = EFS.Term.new("M03")
term = EFS.Term.replace(term, EFS.Term.new("Y10"))
IO.puts(EFS.Term.to_s(term))  # => Y10

# Example term_same_period
# Compare civil periods. The monthly rule compares month numbers across years. Use
# EFS.DateTime.same_period when the year must also match.

first = EFS.DateTime.date(20240115)
last = EFS.DateTime.date(20250115)
IO.puts(EFS.Term.same_period(first, last, EFS.period_monthly()))  # => true
IO.puts(EFS.DateTime.same_period(first, last, EFS.period_monthly()))  # => false

# Example term_set_period
# Change the unit without rescaling the step. Return the updated term.

term = EFS.Term.new("M03")
term = EFS.Term.set_period(term, EFS.period_weekly())
IO.puts(EFS.Term.to_s(term))  # => W03

# Example term_set_step
# Set the signed number of units without changing the period. Return the updated term.

term = EFS.Term.new("M03")
term = EFS.Term.set_step(term, 6)
IO.puts(EFS.Term.to_s(term))  # => M06

# Example term_step
# Return the signed count of units.

term = EFS.Term.new("M03")
IO.puts(EFS.Term.step(term))  # => 3

# Example term_step_assignment
# Set the signed number of units without changing the period. Return the updated term.

term = EFS.Term.new("M03")
term = EFS.Term.step_assignment(term, 6)
IO.puts(EFS.Term.to_s(term))  # => M06

# Example term_to_s
# Format the term as a three-character code. Negative counts, counts above 99 and
# unrepresentable periods raise EFS.Error.

term = EFS.Term.new("M03")
IO.puts(EFS.Term.to_s(term))  # => M03

# Example term_to_stream
# Serialize a term using the native stream insertion operator. The returned code can be read by
# EFS.Term.from_stream.

term = EFS.Term.new("M03")
IO.puts(EFS.Term.to_stream(term))  # => M03

# Example term_to_string
# Format the term as a three-character code. Negative counts, counts above 99 and
# unrepresentable periods raise EFS.Error.

term = EFS.Term.new("M03")
IO.puts(EFS.Term.to_string(term))  # => M03

# Example term_years
# Express the term in nominal years, using 365.242 days or 52 weeks per year.

term = EFS.Term.new("M03")
IO.puts(EFS.Term.years(term))  # => 0.25
