###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : term.rb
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

# Example term_add_term
# call-seq:
#   EFS::Term.add_term(stamp, term) -> Integer
#   EFS::Term.add_term(stamp, term, times) -> Integer
#   EFS::Term.add_term(stamp, term, times, target, nearest) -> Integer
#
# Apply a signed multiple of a term. Daily terms count calendar days. The target selects
# a weekday or day of month and zero disables targeting.

dt = EFS::DateTime
start = dt.date(20240115)
quarter = EFS::Term.new("M03")
p dt.to_s(EFS::Term.add_term(start, quarter)) # => "20240415"
p dt.to_s(EFS::Term.add_term(start, quarter, 2)) # => "20240715"
p dt.to_s(EFS::Term.add_term(start, quarter, 1, 31, false)) # => "20240430"

# Example term_checked_term_offset
# call-seq:
#   EFS::Term.checked_term_offset(value) -> Integer
#
# Check that a signed 64-bit offset fits a native 32-bit step. Excessive offsets raise
# EFS::Error.

p EFS::Term.checked_term_offset(-12) # => -12
begin
  EFS::Term.checked_term_offset(2**31)
rescue EFS::Error => error
  p error.why # => "ERROR: Term offset out of bounds"
end

# Example term_frequency
# call-seq:
#   term.frequency -> Float
#
# Divide the nominal units per year by the signed step. A zero step gives zero.

term = EFS::Term.new("M03")
p term.frequency # => 4.0

# Example term_from_dates
# call-seq:
#   EFS::Term.from_dates(first, last) -> EFS::Term
#
# Return a monthly term when day numbers match and a daily term otherwise. Identical
# dates produce M00.

dt = EFS::DateTime
first = dt.date(20240115)
last = dt.date(20250115)
p EFS::Term.from_dates(first, last).to_s # => "M12"
p EFS::Term.from_dates(first, first).to_s # => "M00"

# Example term_from_stream
# call-seq:
#   EFS::Term.from_stream(text) -> EFS::Term
#
# Read the first whitespace-delimited term code using the native stream extractor.
# Missing or invalid tokens raise EFS::Error.

term = EFS::Term.from_stream("  M03 Y10")
p term.to_s # => "M03"

# Example term_from_string
# call-seq:
#   EFS::Term.from_string(code) -> EFS::Term
#
# Parse an uppercase period and exactly two ASCII digits. Z00 denotes the explicit zero
# period. Signs and spaces raise EFS::Error.

term = EFS::Term.from_string("M03")
p term.period == EFS::PERIOD_MONTHLY # => true
p term.step # => 3

# Example term_from_string_positive_step
# call-seq:
#   EFS::Term.from_string_positive_step(code) -> EFS::Term
#
# Parse an uppercase period and exactly two ASCII digits. Z00 denotes the explicit zero
# period. Signs and spaces raise EFS::Error.

term = EFS::Term.from_string_positive_step("M03")
p term.period == EFS::PERIOD_MONTHLY # => true
p term.step # => 3

# Example term_get_frequency
# call-seq:
#   term.get_frequency -> Float
#
# Divide the nominal units per year by the signed step. A zero step gives zero.

term = EFS::Term.new("M03")
p term.get_frequency # => 4.0

# Example term_get_period
# call-seq:
#   term.get_period -> Integer
#
# Return the stored period code.

term = EFS::Term.new("M03")
p term.get_period == EFS::PERIOD_MONTHLY # => true

# Example term_get_step
# call-seq:
#   term.get_step -> Integer
#
# Return the signed count of units.

term = EFS::Term.new("M03")
p term.get_step # => 3

# Example term_get_years
# call-seq:
#   term.get_years -> Float
#
# Express the term in nominal years, using 365.242 days or 52 weeks per year.

term = EFS::Term.new("M03")
p term.get_years # => 0.25

# Example term_infer_from_dates
# call-seq:
#   EFS::Term.infer_from_dates(first, last) -> EFS::Term
#
# Infer years, half years or months when the day numbers match and days otherwise. Equal
# dates produce Z00.

dt = EFS::DateTime
first = dt.date(20240115)
last = dt.date(20250115)
p EFS::Term.infer_from_dates(first, last).to_s # => "Y01"
p EFS::Term.infer_from_dates(first, first).to_s # => "Z00"

# Example term_initialize_copy
# call-seq:
#   term.initialize_copy(other) -> EFS::Term
#
# Ruby calls this private hook when you use dup or clone. The copy owns independent
# period and step values.

original = EFS::Term.new("M03")
copy = original.dup
copy.step = 6
p original.to_s # => "M03"
p copy.to_s # => "M06"

# Example term_is_daily
# call-seq:
#   term.is_daily -> true or false
#
# Test whether the term is measured in days. The step does not affect the result.

term = EFS::Term.new("D07")
p term.is_daily # => true

# Example term_is_monthly
# call-seq:
#   term.is_monthly -> true or false
#
# Test whether the term is measured in months. The step does not affect the result.

term = EFS::Term.new("M03")
p term.is_monthly # => true

# Example term_is_negative
# call-seq:
#   term.is_negative -> true or false
#
# Test whether the term has a negative step.

term = EFS::Term.new(EFS::PERIOD_MONTHLY, -3)
p term.is_negative # => true

# Example term_is_quarterly
# call-seq:
#   term.is_quarterly -> true or false
#
# Test whether the term is measured in quarters. The step does not affect the result.

term = EFS::Term.new("Q01")
p term.is_quarterly # => true

# Example term_is_semi_annual
# call-seq:
#   term.is_semi_annual -> true or false
#
# Test whether the term is measured in half years. The step does not affect the result.

term = EFS::Term.new("S01")
p term.is_semi_annual # => true

# Example term_is_weekly
# call-seq:
#   term.is_weekly -> true or false
#
# Test whether the term is measured in weeks. The step does not affect the result.

term = EFS::Term.new("W02")
p term.is_weekly # => true

# Example term_is_yearly
# call-seq:
#   term.is_yearly -> true or false
#
# Test whether the term is measured in years. The step does not affect the result.

term = EFS::Term.new("Y10")
p term.is_yearly # => true

# Example term_is_zero
# call-seq:
#   term.is_zero -> true or false
#
# Test for the explicit Z00 period. A daily term with a zero step still has daily units.

term = EFS::Term.new("Z00")
p term.is_zero # => true
p EFS::Term.new("D00").is_zero # => false

# Example term_new
# call-seq:
#   EFS::Term.new() -> EFS::Term
#   EFS::Term.new(code) -> EFS::Term
#   EFS::Term.new(period, step = 1) -> EFS::Term
#   EFS::Term.new(other) -> EFS::Term
#
# Construct a term from a strict three-character code, a period and signed count, or a
# copy. The default is zero daily steps. Use an uppercase unit followed by exactly two
# digits, such as M03. Negative steps require the numeric form.

p EFS::Term.new.to_s # => "D00"
term = EFS::Term.new("M03")
p term.step # => 3
p EFS::Term.new(EFS::PERIOD_WEEKLY, -2).step # => -2
p EFS::Term.new(term).to_s # => "M03"

# Example term_period
# call-seq:
#   term.period -> Integer
#
# Return the stored period code.

term = EFS::Term.new("M03")
p term.period == EFS::PERIOD_MONTHLY # => true

# Example term_period=
# call-seq:
#   term.period = period -> Integer
#
# Change the unit without rescaling the step. A frozen term raises FrozenError.

term = EFS::Term.new("M03")
term.period = EFS::PERIOD_WEEKLY
p term.to_s # => "W03"

# Example term_period_from_string
# call-seq:
#   EFS::Term.period_from_string(name) -> Integer
#
# Resolve a full period name, ignoring case and surrounding whitespace.

p EFS::Term.period_from_string("monthly") == EFS::PERIOD_MONTHLY # => true

# Example term_period_to_s
# call-seq:
#   EFS::Term.period_to_s(period) -> String
#
# Return the full period name. PERIOD_NONE yields "NONE".

p EFS::Term.period_to_s(EFS::PERIOD_MONTHLY) # => "Monthly"
p EFS::Term.period_to_s(EFS::PERIOD_NONE) # => "NONE"

# Example term_period_to_string
# call-seq:
#   EFS::Term.period_to_string(period) -> String
#
# Return the full period name. PERIOD_NONE yields "None".

p EFS::Term.period_to_string(EFS::PERIOD_MONTHLY) # => "Monthly"
p EFS::Term.period_to_string(EFS::PERIOD_NONE) # => "None"

# Example term_replace
# call-seq:
#   term.replace(other) -> EFS::Term
#
# Copy the period and step from another term into this object and return the receiver. A
# frozen receiver raises FrozenError.

term = EFS::Term.new("M03")
term.replace(EFS::Term.new("Y10"))
p term.to_s # => "Y10"

# Example term_same_period
# call-seq:
#   EFS::Term.same_period(first, last, period) -> true or false
#
# Compare civil periods. The monthly rule compares month numbers across years. Use
# EFS::DateTime.same_period when the year must also match.

dt = EFS::DateTime
first = dt.date(20240115)
last = dt.date(20250115)
p EFS::Term.same_period(first, last, EFS::PERIOD_MONTHLY) # => true
p dt.same_period(first, last, EFS::PERIOD_MONTHLY) # => false

# Example term_set_period
# call-seq:
#   term.set_period(period) -> nil
#
# Change the unit without rescaling the step. A frozen term raises FrozenError.

term = EFS::Term.new("M03")
term.set_period(EFS::PERIOD_WEEKLY)
p term.to_s # => "W03"

# Example term_set_step
# call-seq:
#   term.set_step(step) -> nil
#
# Set the signed number of units without changing the period. A frozen term raises
# FrozenError.

term = EFS::Term.new("M03")
term.set_step(6)
p term.to_s # => "M06"

# Example term_step
# call-seq:
#   term.step -> Integer
#
# Return the signed count of units.

term = EFS::Term.new("M03")
p term.step # => 3

# Example term_step=
# call-seq:
#   term.step = step -> Integer
#
# Set the signed number of units without changing the period. A frozen term raises
# FrozenError.

term = EFS::Term.new("M03")
term.step = 6
p term.to_s # => "M06"

# Example term_==
# call-seq:
#   term == other -> true or false
#
# Compare the period and the signed step. Twelve months and one year are different terms.
# Other classes compare as false.

quarter = EFS::Term.new("M03")
p quarter == EFS::Term.new(EFS::PERIOD_MONTHLY, 3) # => true
p EFS::Term.new("M12") == EFS::Term.new("Y01") # => false

# Example term_eql?
# call-seq:
#   term.eql?(other) -> true or false
#
# Apply the same comparison as == when a Hash or uniq compares keys.

quarter = EFS::Term.new("M03")
p quarter.eql?(EFS::Term.new("M03")) # => true

# Example term_hash
# call-seq:
#   term.hash -> Integer
#
# Equal terms share a hash value and find the same Hash entry. Do not change a term while
# it serves as a key.

rates = {EFS::Term.new("M03") => 0.05}
key = EFS::Term.new("M03")
p key.hash == EFS::Term.new("M03").hash # => true
p rates[key] # => 0.05

# Example term_to_s
# call-seq:
#   term.to_s -> String
#
# Format the term as a three-character code. Negative counts, counts above 99 and
# unrepresentable periods raise EFS::Error.

term = EFS::Term.new("M03")
p term.to_s # => "M03"

# Example term_to_stream
# call-seq:
#   term.to_stream -> String
#
# Serialize a term using the native stream insertion operator. The returned code can be
# read by EFS::Term.from_stream.

term = EFS::Term.new("M03")
p term.to_stream # => "M03"

# Example term_to_string
# call-seq:
#   term.to_string -> String
#
# Format the term as a three-character code. Negative counts, counts above 99 and
# unrepresentable periods raise EFS::Error.

term = EFS::Term.new("M03")
p term.to_string # => "M03"

# Example term_years
# call-seq:
#   term.years -> Float
#
# Express the term in nominal years, using 365.242 days or 52 weeks per year.

term = EFS::Term.new("M03")
p term.years # => 0.25
