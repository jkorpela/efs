# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : datetime_calc.exs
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

# Example datetime_add_days
# Advance one day from February 29, preserving the clock time.

stamp = EFS.DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS.DateTime.add_days(stamp, 1)
IO.puts(EFS.DateTime.to_s(shifted))  # => 20240301T12:30:00.000

# Example datetime_add_months
# Advance one month from February 29, preserving the clock time.

stamp = EFS.DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS.DateTime.add_months(stamp, 1)
IO.puts(EFS.DateTime.to_s(shifted))  # => 20240329T12:30:00.000

# Example datetime_add_term
# Add a three-month interval and keep the clock time.

stamp = EFS.DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS.DateTime.add_term(stamp, EFS.Term.new("M03"))
IO.puts(EFS.DateTime.to_s(shifted))  # => 20240529T12:30:00.000

# Example datetime_add_weeks
# Advance one week from February 29, preserving the clock time.

stamp = EFS.DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS.DateTime.add_weeks(stamp, 1)
IO.puts(EFS.DateTime.to_s(shifted))  # => 20240307T12:30:00.000

# Example datetime_add_years
# Advance one year from February 29, preserving the clock time. Clamp to February 28 in a common year.

stamp = EFS.DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS.DateTime.add_years(stamp, 1)
IO.puts(EFS.DateTime.to_s(shifted))  # => 20250228T12:30:00.000

# Example datetime_days_between
# Count the signed difference between civil day numbers. Time fields are ignored.

first = EFS.DateTime.make(2024, 2, 28, 23)
last = EFS.DateTime.date(20240301)
IO.puts(EFS.DateTime.days_between(first, last))  # => 2
IO.puts(EFS.DateTime.days_between(last, first))  # => -2

# Example datetime_same_period
# Compare civil periods, ignoring time. Weeks start on Sunday. Monthly comparisons include the
# year. Quarterly and semiannual comparisons allow spans up to three and six months
# respectively.

first = EFS.DateTime.date(20240201)
IO.puts(EFS.DateTime.same_period(first, EFS.DateTime.date(20240229), EFS.period_monthly()))  # => true
IO.puts(EFS.DateTime.same_period(first, EFS.DateTime.date(20250201), EFS.period_monthly()))  # => false

# Example datetime_sub_days
# Go back one day from February 29, preserving the clock time.

stamp = EFS.DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS.DateTime.sub_days(stamp, 1)
IO.puts(EFS.DateTime.to_s(shifted))  # => 20240228T12:30:00.000

# Example datetime_sub_months
# Go back one month from February 29, preserving the clock time.

stamp = EFS.DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS.DateTime.sub_months(stamp, 1)
IO.puts(EFS.DateTime.to_s(shifted))  # => 20240129T12:30:00.000

# Example datetime_sub_weeks
# Go back one week from February 29, preserving the clock time.

stamp = EFS.DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS.DateTime.sub_weeks(stamp, 1)
IO.puts(EFS.DateTime.to_s(shifted))  # => 20240222T12:30:00.000

# Example datetime_sub_years
# Go back one year from February 29, preserving the clock time. Clamp to February 28 in a common year.

stamp = EFS.DateTime.make(2024, 2, 29, 12, 30)
shifted = EFS.DateTime.sub_years(stamp, 1)
IO.puts(EFS.DateTime.to_s(shifted))  # => 20230228T12:30:00.000
