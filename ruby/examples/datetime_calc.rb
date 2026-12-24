###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : datetime_calc.rb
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

# Example datetime_add_days
# call-seq:
#   EFS::DateTime.add_days(stamp, days) -> Integer
#
# Advance one day from February 29, preserving the clock time.

stamp = EFS::DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS::DateTime.add_days(stamp, 1)
p(EFS::DateTime.to_s(shifted))  # => "20240301T12:30:00.000"

# Example datetime_add_months
# call-seq:
#   EFS::DateTime.add_months(stamp, months) -> Integer
#
# Advance one month from February 29, preserving the clock time.

stamp = EFS::DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS::DateTime.add_months(stamp, 1)
p(EFS::DateTime.to_s(shifted))  # => "20240329T12:30:00.000"

# Example datetime_add_term
# call-seq:
#   EFS::DateTime.add_term(stamp, term, times = 1) -> Integer
#
# Add a three-month interval and keep the clock time.

stamp = EFS::DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS::DateTime.add_term(stamp, EFS::Term.new("M03"))
p(EFS::DateTime.to_s(shifted))  # => "20240529T12:30:00.000"

# Example datetime_add_weeks
# call-seq:
#   EFS::DateTime.add_weeks(stamp, weeks) -> Integer
#
# Advance one week from February 29, preserving the clock time.

stamp = EFS::DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS::DateTime.add_weeks(stamp, 1)
p(EFS::DateTime.to_s(shifted))  # => "20240307T12:30:00.000"

# Example datetime_add_years
# call-seq:
#   EFS::DateTime.add_years(stamp, years) -> Integer
#
# Advance one year from February 29, preserving the clock time. Clamp to February 28 in a common year.

stamp = EFS::DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS::DateTime.add_years(stamp, 1)
p(EFS::DateTime.to_s(shifted))  # => "20250228T12:30:00.000"

# Example datetime_days_between
# call-seq:
#   EFS::DateTime.days_between(first, last) -> Integer
#
# Count the signed difference between civil day numbers. Time fields are ignored.

dt = EFS::DateTime
first = dt.make(2024, 2, 28, 23)
last = dt.date(20240301)
p dt.days_between(first, last) # => 2
p dt.days_between(last, first) # => -2

# Example datetime_same_period
# call-seq:
#   EFS::DateTime.same_period(first, last, period) -> true or false
#
# Compare civil periods, ignoring time. Weeks start on Sunday. Monthly comparisons
# include the year. Quarterly and semiannual comparisons allow spans up to three and six
# months respectively.

dt = EFS::DateTime
first = dt.date(20240201)
p dt.same_period(first, dt.date(20240229), EFS::PERIOD_MONTHLY) # => true
p dt.same_period(first, dt.date(20250201), EFS::PERIOD_MONTHLY) # => false

# Example datetime_sub_days
# call-seq:
#   EFS::DateTime.sub_days(stamp, days) -> Integer
#
# Go back one day from February 29, preserving the clock time.

stamp = EFS::DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS::DateTime.sub_days(stamp, 1)
p(EFS::DateTime.to_s(shifted))  # => "20240228T12:30:00.000"

# Example datetime_sub_months
# call-seq:
#   EFS::DateTime.sub_months(stamp, months) -> Integer
#
# Go back one month from February 29, preserving the clock time.

stamp = EFS::DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS::DateTime.sub_months(stamp, 1)
p(EFS::DateTime.to_s(shifted))  # => "20240129T12:30:00.000"

# Example datetime_sub_weeks
# call-seq:
#   EFS::DateTime.sub_weeks(stamp, weeks) -> Integer
#
# Go back one week from February 29, preserving the clock time.

stamp = EFS::DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS::DateTime.sub_weeks(stamp, 1)
p(EFS::DateTime.to_s(shifted))  # => "20240222T12:30:00.000"

# Example datetime_sub_years
# call-seq:
#   EFS::DateTime.sub_years(stamp, years) -> Integer
#
# Go back one year from February 29, preserving the clock time. Clamp to February 28 in a common year.

stamp = EFS::DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS::DateTime.sub_years(stamp, 1)
p(EFS::DateTime.to_s(shifted))  # => "20230228T12:30:00.000"
