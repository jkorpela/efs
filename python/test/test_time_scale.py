# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : test_time_scale.py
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

from oracle import OracleTest, efs


class TestTimeScale(OracleTest):
    scope = efs.DateTime.TimeScale

    def test_method_coverage(self):
        self.check_method_coverage()

    def test_scale_from_string(self):
        self.compare("timescale_scale_from_string", efs.DateTime.TimeScale.scale_from_string("TDT"))

    def test_scale_name(self):
        self.compare("timescale_scale_name", efs.DateTime.TimeScale.scale_name("TT"))

    def test_make(self):
        result = efs.DateTime.TimeScale.make("UTC", 2016, 12, 31, 23, 59, 60, 123456789)
        self.compare("timescale_make", result)
        self.compare("timescale_make.text", efs.DateTime.TimeScale.to_s(result))

    def test_parse(self):
        result = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        self.compare("timescale_parse", result)
        self.compare("timescale_parse.text", efs.DateTime.TimeScale.to_s(result))

    def test_to_s(self):
        leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
        self.compare("timescale_to_s", efs.DateTime.TimeScale.to_s(leap))

    def test_convert(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        context = {"utc_date": 20170101, "dut1": 0.59072865}
        result = efs.DateTime.TimeScale.convert(utc, "UT1", context)
        self.compare("timescale_convert", result)
        self.compare("timescale_convert.text", efs.DateTime.TimeScale.to_s(result))

    def test_convert_atomic(self):
        leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
        result = efs.DateTime.TimeScale.convert(leap, "TAI")
        self.compare("timescale_convert.atomic", result)
        self.compare("timescale_convert.atomic.text", efs.DateTime.TimeScale.to_s(result))

    def test_elapsed(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
        self.compare("timescale_elapsed", efs.DateTime.TimeScale.elapsed(leap, utc))

    def test_elapsed_contexts(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
        context = {"utc_date": 20170101, "dut1": 0.59072865}
        ut1 = efs.DateTime.TimeScale.convert(utc, "UT1", context)
        leap_context = {"utc_date": 20161231, "dut1": -0.40871789}
        previous_ut1 = efs.DateTime.TimeScale.convert(leap, "UT1", leap_context)
        self.compare("timescale_elapsed.contexts", efs.DateTime.TimeScale.elapsed(previous_ut1, ut1, leap_context, context))

    def test_tai_minus_utc(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        self.compare("timescale_tai_minus_utc", efs.DateTime.TimeScale.tai_minus_utc(utc))

    def test_tai_minus_utc_leap(self):
        leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
        self.compare("timescale_tai_minus_utc.leap", efs.DateTime.TimeScale.tai_minus_utc(leap))

    def test_ut1_minus_utc(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        context = {"utc_date": 20170101, "dut1": 0.59072865}
        self.compare("timescale_ut1_minus_utc", efs.DateTime.TimeScale.ut1_minus_utc(utc, context))

    def test_tt_minus_ut1(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        context = {"utc_date": 20170101, "dut1": 0.59072865}
        self.compare("timescale_tt_minus_ut1", efs.DateTime.TimeScale.tt_minus_ut1(utc, context))

    def test_seconds_of_day(self):
        leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
        self.compare("timescale_seconds_of_day", efs.DateTime.TimeScale.seconds_of_day(leap))

    def test_utc_day_length(self):
        leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
        self.compare("timescale_utc_day_length", efs.DateTime.TimeScale.utc_day_length(leap))

    def test_utc_day_length_normal(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        self.compare("timescale_utc_day_length.normal", efs.DateTime.TimeScale.utc_day_length(utc))

    def test_julian_date(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        self.compare("timescale_julian_date", efs.DateTime.TimeScale.julian_date(utc, "MJD"))

    def test_julian_date_leap(self):
        leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
        self.compare("timescale_julian_date.leap", efs.DateTime.TimeScale.julian_date(leap))

    def test_from_julian_date(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        jd = efs.DateTime.TimeScale.julian_date(utc, "MJD")
        result = efs.DateTime.TimeScale.from_julian_date(jd)
        self.compare("timescale_from_julian_date", result)
        self.compare("timescale_from_julian_date.text", efs.DateTime.TimeScale.to_s(result))

    def test_from_julian_date_leap(self):
        leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
        leap_jd = efs.DateTime.TimeScale.julian_date(leap)
        result = efs.DateTime.TimeScale.from_julian_date(leap_jd)
        self.compare("timescale_from_julian_date.leap", result)
        self.compare("timescale_from_julian_date.leap.text", efs.DateTime.TimeScale.to_s(result))

    def test_julian_centuries(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        tt = efs.DateTime.TimeScale.convert(utc, "TT")
        self.compare("timescale_julian_centuries", efs.DateTime.TimeScale.julian_centuries(tt))

    def test_seconds_since_j2000(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        self.compare("timescale_seconds_since_j2000", efs.DateTime.TimeScale.seconds_since_j2000(utc))

    def test_seconds_since_j2000_split(self):
        before = efs.DateTime.TimeScale.make("TT", 2000, 1, 1, 11, 59, 59, 999999999)
        self.compare("timescale_seconds_since_j2000.split", efs.DateTime.TimeScale.seconds_since_j2000(before, None, True))

    def test_from_seconds_since_j2000(self):
        result = efs.DateTime.TimeScale.from_seconds_since_j2000(0, "UTC")
        self.compare("timescale_from_seconds_since_j2000", result)
        self.compare("timescale_from_seconds_since_j2000.text", efs.DateTime.TimeScale.to_s(result))

    def test_from_seconds_since_j2000_split(self):
        result = efs.DateTime.TimeScale.from_seconds_since_j2000([-1, 999999999])
        self.compare("timescale_from_seconds_since_j2000.split", result)
        self.compare("timescale_from_seconds_since_j2000.split.text", efs.DateTime.TimeScale.to_s(result))

    def test_gps_week(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        self.compare("timescale_gps_week", efs.DateTime.TimeScale.gps_week(utc))

    def test_gps_week_rollover(self):
        rollover = efs.DateTime.TimeScale.make("UTC", 2019, 4, 7, 0, 0, 0, 1)
        self.compare("timescale_gps_week.rollover", efs.DateTime.TimeScale.gps_week(rollover))

    def test_from_gps_week(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        week = efs.DateTime.TimeScale.gps_week(utc)
        result = efs.DateTime.TimeScale.from_gps_week(week)
        self.compare("timescale_from_gps_week", result)
        self.compare("timescale_from_gps_week.text", efs.DateTime.TimeScale.to_s(result))

    def test_from_gps_week_rollover(self):
        result = efs.DateTime.TimeScale.from_gps_week([2048, 18000000001])
        self.compare("timescale_from_gps_week.rollover", result)
        self.compare("timescale_from_gps_week.rollover.text", efs.DateTime.TimeScale.to_s(result))

    def test_tdb_minus_tt(self):
        utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
        tt = efs.DateTime.TimeScale.convert(utc, "TT")
        self.compare("timescale_tdb_minus_tt", efs.DateTime.TimeScale.tdb_minus_tt(tt))


if __name__ == "__main__":
    import unittest
    unittest.main()
