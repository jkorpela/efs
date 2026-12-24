# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : test_time_edges.py
# * Date    : 12/21/2026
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

import unittest

from oracle import OracleTest, efs

TS = efs.DateTime.TimeScale

class TestTimeEdges(OracleTest):
    def test_all_scales_during_leap_second(self):
        leap = TS.parse("UTC", "2016-12-31T23:59:60.123456789Z")
        context = {"utc_date": 20161231, "dut1": -0.40871789}
        for scale in ("UTC", "TAI", "TT", "UT1", "TCG", "TDB", "TCB", "GPS"):
            with self.subTest(scale=scale):
                reading = TS.convert(leap, scale, context)
                self.compare(f"leap.{scale}", reading)
                self.assertEqual(TS.convert(reading, "UTC", context), leap)


if __name__ == "__main__":
    unittest.main()
