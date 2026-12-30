###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : test_term.rb
# Date    : 12/17/2026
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

require_relative "oracle"

class TestTerm < OracleTest
  covers EFS::Term

  def test_new
    compare "defaultTerm", T.new.to_s
    compare "numericTerm", T.new(PERIOD_SEMIANNUAL).to_s
    compare "to_s", T.new("M03").to_s
    compare "copy", T.new(T.new("M03")).to_s
  end

  def test_initialize_copy
    original = T.new("M03")
    copy = original.dup
    compare "copy", copy.to_s
    copy.period = PERIOD_YEARLY
    copy.step = 10
    GC.start
    GC.compact if GC.respond_to?(:compact)
    compare "term.original", original.to_s
    compare "term.step_assignment", copy.to_s
  end

  def test_replace
    term = T.new
    assert_same term, term.replace(T.new("M03"))
    compare "assignment", term.to_s
    term.freeze
    assert_raises(FrozenError) { term.replace(T.new("M01")) }
  end

  define_method(:"test_==") do
    assert T.new("M03") == T.new(PERIOD_MONTHLY, 3)
    refute T.new("M03") == T.new("M04")
    refute T.new("M12") == T.new("Y01")
    refute T.new("M03") == "M03"
    refute T.new("M03") == nil
  end

  def test_eql?
    assert T.new("M03").eql?(T.new("M03"))
    refute T.new("M03").eql?(T.new("W03"))
    refute T.new("M03").eql?(3)
  end

  def test_hash
    assert_equal T.new("M03").hash, T.new("M03").hash
    assert_equal :found, {T.new("M03") => :found}[T.new("M03")]
    assert_equal 2, [T.new("M03"), T.new("M03"), T.new(PERIOD_MONTHLY, -3)].uniq.size
  end

  def test_set_period
    term = T.new("M03")
    term.set_period(PERIOD_WEEKLY)
    compare "set_period", term.to_s
    term.set_period(PERIOD_YEARLY)
    compare "set_period.compat", term.period
  end

  def test_set_step
    term = T.new("W03")
    term.set_step(-2)
    compare "set_step", term.step
    term = T.new(PERIOD_YEARLY, -2)
    term.set_step(10)
    compare "set_step.compat", term.to_s
    term.freeze
    assert_raises(FrozenError) { term.set_step(1) }
  end

  def test_period_assignment
    term = T.new("M03")
    term.period = PERIOD_YEARLY
    compare "term.period_assignment", term.to_s
  end

  def test_step_assignment
    term = T.new("Y03")
    term.step = 10
    compare "term.step_assignment", term.to_s
  end

  def test_period
    compare "period", T.new("M03").period
  end

  def test_step
    compare "step", T.new("M03").step
  end

  def test_frequency
    compare "frequency", T.new("M03").frequency
  end

  def test_years
    compare "years", T.new("M03").years
  end

  def test_get_period
    compare "get_period", T.new("M03").get_period
  end

  def test_get_step
    compare "get_step", T.new("M03").get_step
  end

  def test_get_frequency
    compare "get_frequency", T.new("M03").get_frequency
  end

  def test_get_years
    compare "get_years", T.new("M03").get_years
  end

  def test_to_s
    compare "to_s", T.new("M03").to_s
  end

  def test_to_string
    compare "term.to_string", T.new("M03").to_string
  end

  def test_is_negative
    compare_spellings "is_negative", T.new(PERIOD_WEEKLY, -2).is_negative
  end

  def test_is_daily
    compare_spellings "is_daily", T.new("D07").is_daily
  end

  def test_is_weekly
    compare_spellings "is_weekly", T.new("W02").is_weekly
  end

  def test_is_monthly
    compare_spellings "is_monthly", T.new("M03").is_monthly
  end

  def test_is_yearly
    compare_spellings "is_yearly", T.new("Y01").is_yearly
  end

  def test_is_zero
    compare_spellings "is_zero", T.new("Z00").is_zero
  end

  def test_is_semi_annual
    compare_spellings "is_semi_annual", T.new("S01").is_semi_annual
  end

  def test_is_quarterly
    compare_spellings "is_quarterly", T.new("Q01").is_quarterly
  end

  def test_from_string
    compare_spellings "term.from_string", T.from_string("M03").to_s
  end

  def test_from_string_positive_step
    compare_spellings "from_string_positive_step", T.from_string_positive_step("M03").to_s
  end

  def test_period_to_s
    compare "period_to_s", T.period_to_s(PERIOD_MONTHLY)
  end

  def test_period_from_string
    compare "period_from_string", T.period_from_string("Monthly")
    compare "period_from_string.compat", T.period_from_string("Quarterly")
  end

  def test_period_to_string
    compare "period_to_string", T.period_to_string(PERIOD_QUARTERLY)
  end

  def test_checked_term_offset
    compare "checked_term_offset", T.checked_term_offset(-2147483648)
  end

  def test_from_dates
    compare "from_dates", T.from_dates(D.date(20240115), D.date(20250115)).to_s
  end

  def test_infer_from_dates
    compare "infer_from_dates", T.infer_from_dates(D.date(20240115), D.date(20250115)).to_s
  end

  def test_same_period
    compare "term.same_period", T.same_period(D.date(20240115), D.date(20250115), PERIOD_MONTHLY)
  end

  def test_add_term
    trade = D.date(20240115)
    interval = T.new("M03")
    compare "term.add_term.0", T.add_term(trade, interval)
    compare "term.add_term.1", T.add_term(trade, interval, 2)
    compare "term.add_term.2", T.add_term(trade, interval, 2, 31, false)
  end

  def test_to_stream
    compare "write_term", T.new("M03").to_stream
  end

  def test_from_stream
    compare "read_term", T.from_stream("M03").to_s
    assert_raises(EFS::Error) { T.from_stream("") }
  end
end
