# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : term.py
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

from copy import copy as copy_term
from pathlib import Path
import sys

if "efs" not in sys.modules:
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "build/python"))
import efs

# Example term_add_term
# Apply a signed multiple of a term. Daily terms count calendar days. The target selects a
# weekday or day of month and zero disables targeting.

dt = efs.DateTime
start = dt.date(20240115)
quarter = efs.Term.new("M03")
print(dt.to_s(efs.Term.add_term(start, quarter)))  # => 20240415
print(dt.to_s(efs.Term.add_term(start, quarter, 2)))  # => 20240715
print(dt.to_s(efs.Term.add_term(start, quarter, 1, 31, False)))  # => 20240430

# Example term_checked_term_offset
# Check that a signed 64-bit offset fits a native 32-bit step. Excessive offsets raise
# efs.Error.

print(efs.Term.checked_term_offset(-12))  # => -12
try:
    efs.Term.checked_term_offset(2**31)
except efs.Error as error:
    print(error.why())  # => ERROR: Term offset out of bounds

# Example term_frequency
# Divide the nominal units per year by the signed step. A zero step gives zero.

term = efs.Term.new("M03")
print(term.frequency())  # => 4.0

# Example term_from_dates
# Return a monthly term when day numbers match and a daily term otherwise. Identical dates
# produce M00.

dt = efs.DateTime
first = dt.date(20240115)
last = dt.date(20250115)
print(efs.Term.from_dates(first, last).to_s())  # => M12
print(efs.Term.from_dates(first, first).to_s())  # => M00

# Example term_from_stream
# Read the first whitespace-delimited term code using the native stream extractor. Missing
# or invalid tokens raise efs.Error.

term = efs.Term.from_stream("  M03 Y10")
print(term.to_s())  # => M03

# Example term_from_string
# Parse an uppercase period and exactly two ASCII digits. Z00 denotes the explicit zero
# period. Signs and spaces raise efs.Error.

term = efs.Term.from_string("M03")
print(term.period == efs.PERIOD_MONTHLY)  # => True
print(term.step)  # => 3

# Example term_from_string_positive_step
# Parse an uppercase period and exactly two ASCII digits. Z00 denotes the explicit zero
# period. Signs and spaces raise efs.Error.

term = efs.Term.from_string_positive_step("M03")
print(term.period == efs.PERIOD_MONTHLY)  # => True
print(term.step)  # => 3

# Example term_get_frequency
# Divide the nominal units per year by the signed step. A zero step gives zero.

term = efs.Term.new("M03")
print(term.get_frequency())  # => 4.0

# Example term_get_period
# Return the stored period code.

term = efs.Term.new("M03")
print(term.get_period() == efs.PERIOD_MONTHLY)  # => True

# Example term_get_step
# Return the signed count of units.

term = efs.Term.new("M03")
print(term.get_step())  # => 3

# Example term_get_years
# Express the term in nominal years, using 365.242 days or 52 weeks per year.

term = efs.Term.new("M03")
print(term.get_years())  # => 0.25

# Example term_infer_from_dates
# Infer years, half years or months when the day numbers match and days otherwise. Equal
# dates produce Z00.

dt = efs.DateTime
first = dt.date(20240115)
last = dt.date(20250115)
print(efs.Term.infer_from_dates(first, last).to_s())  # => Y01
print(efs.Term.infer_from_dates(first, first).to_s())  # => Z00

# Example term_initialize_copy
# Copy the period and step into an independent term.

original = efs.Term.new("M03")
copy = copy_term(original)
copy.step = 6
print(original.to_s())  # => M03
print(copy.to_s())  # => M06

# Example term_is_daily
# Test whether the term is measured in days. The step does not affect the result.

term = efs.Term.new("D07")
print(term.is_daily())  # => True

# Example term_is_monthly
# Test whether the term is measured in months. The step does not affect the result.

term = efs.Term.new("M03")
print(term.is_monthly())  # => True

# Example term_is_negative
# Test whether the term has a negative step.

term = efs.Term.new(efs.PERIOD_MONTHLY, -3)
print(term.is_negative())  # => True

# Example term_is_quarterly
# Test whether the term is measured in quarters. The step does not affect the result.

term = efs.Term.new("Q01")
print(term.is_quarterly())  # => True

# Example term_is_semi_annual
# Test whether the term is measured in half years. The step does not affect the result.

term = efs.Term.new("S01")
print(term.is_semi_annual())  # => True

# Example term_is_weekly
# Test whether the term is measured in weeks. The step does not affect the result.

term = efs.Term.new("W02")
print(term.is_weekly())  # => True

# Example term_is_yearly
# Test whether the term is measured in years. The step does not affect the result.

term = efs.Term.new("Y10")
print(term.is_yearly())  # => True

# Example term_is_zero
# Test for the explicit Z00 period. A daily term with a zero step still has daily units.

term = efs.Term.new("Z00")
print(term.is_zero())  # => True
print(efs.Term.new("D00").is_zero())  # => False

# Example term_new
# Construct a term from a strict three-character code, a period and signed count, or a copy.
# The default is zero daily steps. Use an uppercase unit followed by exactly two digits,
# such as M03. Negative steps require the numeric form.

print(efs.Term.new().to_s())  # => D00
term = efs.Term.new("M03")
print(term.step)  # => 3
print(efs.Term.new(efs.PERIOD_WEEKLY, -2).step)  # => -2
print(efs.Term.new(term).to_s())  # => M03

# Example term_period
# Return the stored period code.

term = efs.Term.new("M03")
print(term.period == efs.PERIOD_MONTHLY)  # => True

# Example term_period_assignment
# Change the unit without rescaling the step.

term = efs.Term.new("M03")
term.period = efs.PERIOD_WEEKLY
print(term.to_s())  # => W03

# Example term_period_from_string
# Resolve a full period name, ignoring case and surrounding whitespace.

print(efs.Term.period_from_string("monthly") == efs.PERIOD_MONTHLY)  # => True

# Example term_period_to_s
# Return the full period name. PERIOD_NONE yields "NONE".

print(efs.Term.period_to_s(efs.PERIOD_MONTHLY))  # => Monthly
print(efs.Term.period_to_s(efs.PERIOD_NONE))  # => NONE

# Example term_period_to_string
# Return the full period name. PERIOD_NONE yields "None".

print(efs.Term.period_to_string(efs.PERIOD_MONTHLY))  # => Monthly
print(efs.Term.period_to_string(efs.PERIOD_NONE))  # => None

# Example term_replace
# Copy the period and step from another term into this object and return the receiver.

term = efs.Term.new("M03")
term.replace(efs.Term.new("Y10"))
print(term.to_s())  # => Y10

# Example term_same_period
# Compare civil periods. The monthly rule compares month numbers across years. Use
# efs.DateTime.same_period when the year must also match.

dt = efs.DateTime
first = dt.date(20240115)
last = dt.date(20250115)
print(efs.Term.same_period(first, last, efs.PERIOD_MONTHLY))  # => True
print(dt.same_period(first, last, efs.PERIOD_MONTHLY))  # => False

# Example term_set_period
# Change the unit without rescaling the step.

term = efs.Term.new("M03")
term.set_period(efs.PERIOD_WEEKLY)
print(term.to_s())  # => W03

# Example term_set_step
# Set the signed number of units without changing the period.

term = efs.Term.new("M03")
term.set_step(6)
print(term.to_s())  # => M06

# Example term_step
# Return the signed count of units.

term = efs.Term.new("M03")
print(term.step)  # => 3

# Example term_step_assignment
# Set the signed number of units without changing the period.

term = efs.Term.new("M03")
term.step = 6
print(term.to_s())  # => M06

# Example term_to_s
# Format the term as a three-character code. Negative counts, counts above 99 and
# unrepresentable periods raise efs.Error.

term = efs.Term.new("M03")
print(term.to_s())  # => M03

# Example term_to_stream
# Serialize a term using the native stream insertion operator. The returned code can be read
# by efs.Term.from_stream.

term = efs.Term.new("M03")
print(term.to_stream())  # => M03

# Example term_to_string
# Format the term as a three-character code. Negative counts, counts above 99 and
# unrepresentable periods raise efs.Error.

term = efs.Term.new("M03")
print(term.to_string())  # => M03

# Example term_years
# Express the term in nominal years, using 365.242 days or 52 weeks per year.

term = efs.Term.new("M03")
print(term.years())  # => 0.25
