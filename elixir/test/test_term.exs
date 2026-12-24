# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : test_term.exs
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

Code.require_file("test_helper.exs", __DIR__)

defmodule EFS.TestTerm do
  use ExUnit.Case
  import EFS.Oracle

  test "new" do
    compare("defaultTerm", EFS.Term.to_s(EFS.Term.new()))
    compare("numericTerm", EFS.Term.to_s(EFS.Term.new(EFS.period_semiannual())))
    compare("to_s", EFS.Term.to_s(EFS.Term.new("M03")))
    compare("copy", EFS.Term.to_s(EFS.Term.new(EFS.Term.new("M03"))))
  end

  test "initialize_copy" do
    original = EFS.Term.new("M03")
    copy = EFS.Term.initialize_copy(original)
    compare("copy", EFS.Term.to_s(copy))
    copy = EFS.Term.period_assignment(copy, EFS.period_yearly())
    copy = EFS.Term.step_assignment(copy, 10)
    compare("term.original", EFS.Term.to_s(original))
    compare("term.step_assignment", EFS.Term.to_s(copy))
  end

  test "replace" do
    term = EFS.Term.new()
    term = EFS.Term.replace(term, EFS.Term.new("M03"))
    compare("assignment", EFS.Term.to_s(term))
    updated = EFS.Term.replace(term, EFS.Term.new("M01"))
    refute updated == term
    assert EFS.Term.to_s(term) == "M03"
  end

  test "set_period" do
    term = EFS.Term.new("M03")
    term = EFS.Term.set_period(term, EFS.period_weekly())
    compare("set_period", EFS.Term.to_s(term))
    term = EFS.Term.set_period(term, EFS.period_yearly())
    compare("set_period.compat", EFS.Term.period(term))
  end

  test "set_step" do
    term = EFS.Term.new("W03")
    term = EFS.Term.set_step(term, -2)
    compare("set_step", EFS.Term.step(term))
    term = EFS.Term.new(EFS.period_yearly(), -2)
    term = EFS.Term.set_step(term, 10)
    compare("set_step.compat", EFS.Term.to_s(term))
    updated = EFS.Term.set_step(term, 1)
    refute updated == term
    assert EFS.Term.to_s(term) == "Y10"
  end

  test "period_assignment" do
    term = EFS.Term.new("M03")
    term = EFS.Term.period_assignment(term, EFS.period_yearly())
    compare("term.period_assignment", EFS.Term.to_s(term))
  end

  test "step_assignment" do
    term = EFS.Term.new("Y03")
    term = EFS.Term.step_assignment(term, 10)
    compare("term.step_assignment", EFS.Term.to_s(term))
  end

  test "period" do
    compare("period", EFS.Term.period(EFS.Term.new("M03")))
  end

  test "step" do
    compare("step", EFS.Term.step(EFS.Term.new("M03")))
  end

  test "frequency" do
    compare("frequency", EFS.Term.frequency(EFS.Term.new("M03")))
  end

  test "years" do
    compare("years", EFS.Term.years(EFS.Term.new("M03")))
  end

  test "get_period" do
    compare("get_period", EFS.Term.get_period(EFS.Term.new("M03")))
  end

  test "get_step" do
    compare("get_step", EFS.Term.get_step(EFS.Term.new("M03")))
  end

  test "get_frequency" do
    compare("get_frequency", EFS.Term.get_frequency(EFS.Term.new("M03")))
  end

  test "get_years" do
    compare("get_years", EFS.Term.get_years(EFS.Term.new("M03")))
  end

  test "to_s" do
    compare("to_s", EFS.Term.to_s(EFS.Term.new("M03")))
  end

  test "to_string" do
    compare("term.to_string", EFS.Term.to_string(EFS.Term.new("M03")))
  end

  test "is_negative" do
    compare_spellings("is_negative", EFS.Term.is_negative(EFS.Term.new(EFS.period_weekly(), -2)))
  end

  test "is_daily" do
    compare_spellings("is_daily", EFS.Term.is_daily(EFS.Term.new("D07")))
  end

  test "is_weekly" do
    compare_spellings("is_weekly", EFS.Term.is_weekly(EFS.Term.new("W02")))
  end

  test "is_monthly" do
    compare_spellings("is_monthly", EFS.Term.is_monthly(EFS.Term.new("M03")))
  end

  test "is_yearly" do
    compare_spellings("is_yearly", EFS.Term.is_yearly(EFS.Term.new("Y01")))
  end

  test "is_zero" do
    compare_spellings("is_zero", EFS.Term.is_zero(EFS.Term.new("Z00")))
  end

  test "is_semi_annual" do
    compare_spellings("is_semi_annual", EFS.Term.is_semi_annual(EFS.Term.new("S01")))
  end

  test "is_quarterly" do
    compare_spellings("is_quarterly", EFS.Term.is_quarterly(EFS.Term.new("Q01")))
  end

  test "from_string" do
    compare_spellings("term.from_string", EFS.Term.to_s(EFS.Term.from_string("M03")))
  end

  test "from_string_positive_step" do
    compare_spellings(
      "from_string_positive_step",
      EFS.Term.to_s(EFS.Term.from_string_positive_step("M03"))
    )
  end

  test "period_to_s" do
    compare("period_to_s", EFS.Term.period_to_s(EFS.period_monthly()))
  end

  test "period_from_string" do
    compare("period_from_string", EFS.Term.period_from_string("Monthly"))
    compare("period_from_string.compat", EFS.Term.period_from_string("Quarterly"))
  end

  test "period_to_string" do
    compare("period_to_string", EFS.Term.period_to_string(EFS.period_quarterly()))
  end

  test "checked_term_offset" do
    compare("checked_term_offset", EFS.Term.checked_term_offset(-2_147_483_648))
  end

  test "from_dates" do
    compare(
      "from_dates",
      EFS.Term.to_s(
        EFS.Term.from_dates(EFS.DateTime.date(20_240_115), EFS.DateTime.date(20_250_115))
      )
    )
  end

  test "infer_from_dates" do
    compare(
      "infer_from_dates",
      EFS.Term.to_s(
        EFS.Term.infer_from_dates(EFS.DateTime.date(20_240_115), EFS.DateTime.date(20_250_115))
      )
    )
  end

  test "same_period" do
    compare(
      "term.same_period",
      EFS.Term.same_period(
        EFS.DateTime.date(20_240_115),
        EFS.DateTime.date(20_250_115),
        EFS.period_monthly()
      )
    )
  end

  test "add_term" do
    trade = EFS.DateTime.date(20_240_115)
    interval = EFS.Term.new("M03")
    compare("term.add_term.0", EFS.Term.add_term(trade, interval))
    compare("term.add_term.1", EFS.Term.add_term(trade, interval, 2))
    compare("term.add_term.2", EFS.Term.add_term(trade, interval, 2, 31, false))
  end

  test "to_stream" do
    compare("write_term", EFS.Term.to_stream(EFS.Term.new("M03")))
  end

  test "from_stream" do
    compare("read_term", EFS.Term.to_s(EFS.Term.from_stream("M03")))

    assert_raise EFS.Error, fn ->
      EFS.Term.from_stream("")
    end
  end

  test "native method coverage" do
    check_method_coverage(__MODULE__, "term")
  end
end
