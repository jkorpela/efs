# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : test_term.py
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

from copy import copy as copy_term
import gc
import unittest
from oracle import OracleTest, efs

D = efs.DateTime
T = efs.Term

class TestTerm(OracleTest):
    scope = efs.Term

    def test_method_coverage(self):
        self.check_method_coverage()

    def test_new(self):
        self.compare("defaultTerm", T.new().to_s())
        self.compare("numericTerm", T.new(efs.PERIOD_SEMIANNUAL).to_s())
        self.compare("to_s", T.new("M03").to_s())
        self.compare("copy", T.new(T.new("M03")).to_s())

    def test_initialize_copy(self):
        original = T.new("M03")
        copy = copy_term(original)
        self.compare("copy", copy.to_s())
        copy.period = efs.PERIOD_YEARLY
        copy.step = 10
        gc.collect()
        self.compare("term.original", original.to_s())
        self.compare("term.step_assignment", copy.to_s())

    def test_replace(self):
        term = T.new()
        self.assertIs(term, term.replace(T.new("M03")))
        self.compare("assignment", term.to_s())
        term.freeze()
        with self.assertRaises(TypeError):
            term.replace(T.new("M01"))

    def test_equality(self):
        self.assertEqual(T("M03"), T(efs.PERIOD_MONTHLY, 3))
        self.assertNotEqual(T("M03"), T("M04"))
        self.assertNotEqual(T("M12"), T("Y01"))
        self.assertNotEqual(T("M03"), "M03")
        self.assertFalse(T("M03") == T("M03")._parts)
        # Freezing controls updates and does not change the value.
        self.assertEqual(T("M03").freeze(), T("M03"))

    def test_hash(self):
        self.assertEqual({T("M03"): 1}[T("M03")], 1)
        self.assertEqual(len({T("M03"), T("M03"), T(efs.PERIOD_MONTHLY, -3)}), 2)

    def test_set_period(self):
        term = T.new("M03")
        term.set_period(efs.PERIOD_WEEKLY)
        self.compare("set_period", term.to_s())
        term.set_period(efs.PERIOD_YEARLY)
        self.compare("set_period.compat", term.period)

    def test_set_step(self):
        term = T.new("W03")
        term.set_step(-2)
        self.compare("set_step", term.step)
        term = T.new(efs.PERIOD_YEARLY, -2)
        term.set_step(10)
        self.compare("set_step.compat", term.to_s())
        term.freeze()
        with self.assertRaises(TypeError):
            term.set_step(1)

    def test_period_assignment(self):
        term = T.new("M03")
        term.period = efs.PERIOD_YEARLY
        self.compare("term.period_assignment", term.to_s())

    def test_step_assignment(self):
        term = T.new("Y03")
        term.step = 10
        self.compare("term.step_assignment", term.to_s())

    def test_period(self):
        self.compare("period", T.new("M03").period)

    def test_step(self):
        self.compare("step", T.new("M03").step)

    def test_frequency(self):
        self.compare("frequency", T.new("M03").frequency())

    def test_years(self):
        self.compare("years", T.new("M03").years())

    def test_get_period(self):
        self.compare("get_period", T.new("M03").get_period())

    def test_get_step(self):
        self.compare("get_step", T.new("M03").get_step())

    def test_get_frequency(self):
        self.compare("get_frequency", T.new("M03").get_frequency())

    def test_get_years(self):
        self.compare("get_years", T.new("M03").get_years())

    def test_to_s(self):
        self.compare("to_s", T.new("M03").to_s())

    def test_to_string(self):
        self.compare("term.to_string", T.new("M03").to_string())

    def test_is_negative(self):
        self.compare_spellings("is_negative", T.new(efs.PERIOD_WEEKLY, -2).is_negative())

    def test_is_daily(self):
        self.compare_spellings("is_daily", T.new("D07").is_daily())

    def test_is_weekly(self):
        self.compare_spellings("is_weekly", T.new("W02").is_weekly())

    def test_is_monthly(self):
        self.compare_spellings("is_monthly", T.new("M03").is_monthly())

    def test_is_yearly(self):
        self.compare_spellings("is_yearly", T.new("Y01").is_yearly())

    def test_is_zero(self):
        self.compare_spellings("is_zero", T.new("Z00").is_zero())

    def test_is_semi_annual(self):
        self.compare_spellings("is_semi_annual", T.new("S01").is_semi_annual())

    def test_is_quarterly(self):
        self.compare_spellings("is_quarterly", T.new("Q01").is_quarterly())

    def test_from_string(self):
        self.compare_spellings("term.from_string", T.from_string("M03").to_s())

    def test_from_string_positive_step(self):
        self.compare_spellings("from_string_positive_step", T.from_string_positive_step("M03").to_s())

    def test_period_to_s(self):
        self.compare("period_to_s", T.period_to_s(efs.PERIOD_MONTHLY))

    def test_period_from_string(self):
        self.compare("period_from_string", T.period_from_string("Monthly"))
        self.compare("period_from_string.compat", T.period_from_string("Quarterly"))

    def test_period_to_string(self):
        self.compare("period_to_string", T.period_to_string(efs.PERIOD_QUARTERLY))

    def test_checked_term_offset(self):
        self.compare("checked_term_offset", T.checked_term_offset(-2147483648))

    def test_from_dates(self):
        self.compare("from_dates", T.from_dates(D.date(20240115), D.date(20250115)).to_s())

    def test_infer_from_dates(self):
        self.compare("infer_from_dates", T.infer_from_dates(D.date(20240115), D.date(20250115)).to_s())

    def test_same_period(self):
        self.compare("term.same_period", T.same_period(D.date(20240115), D.date(20250115), efs.PERIOD_MONTHLY))

    def test_add_term(self):
        trade = D.date(20240115)
        interval = T.new("M03")
        self.compare("term.add_term.0", T.add_term(trade, interval))
        self.compare("term.add_term.1", T.add_term(trade, interval, 2))
        self.compare("term.add_term.2", T.add_term(trade, interval, 2, 31, False))

    def test_to_stream(self):
        self.compare("write_term", T.new("M03").to_stream())

    def test_from_stream(self):
        self.compare("read_term", T.from_stream("M03").to_s())
        with self.assertRaises(efs.Error):
            T.from_stream("")

if __name__ == "__main__":
    unittest.main()
