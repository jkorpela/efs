###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : test_time_scale.rb
# Date    : 12/21/2026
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

class TestTimeScale < OracleTest
  covers EFS::DateTime::TimeScale

  def test_scale_from_string
    compare "timescale_scale_from_string", EFS::DateTime::TimeScale.scale_from_string("TDT")
  end

  def test_scale_name
    compare "timescale_scale_name", EFS::DateTime::TimeScale.scale_name("TT")
  end

  def test_make
    result = EFS::DateTime::TimeScale.make("UTC", 2016, 12, 31, 23, 59, 60, 123456789)
    compare "timescale_make", result
    compare "timescale_make.text", EFS::DateTime::TimeScale.to_s(result)
  end

  def test_parse
    result = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    compare "timescale_parse", result
    compare "timescale_parse.text", EFS::DateTime::TimeScale.to_s(result)
  end

  def test_to_s
    leap = EFS::DateTime::TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    compare "timescale_to_s", EFS::DateTime::TimeScale.to_s(leap)
  end

  def test_convert
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    context = {"utc_date" => 20170101, "dut1" => 0.59072865}
    result = EFS::DateTime::TimeScale.convert(utc, "UT1", context)
    compare "timescale_convert", result
    compare "timescale_convert.text", EFS::DateTime::TimeScale.to_s(result)
  end

  def test_convert_atomic
    leap = EFS::DateTime::TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    result = EFS::DateTime::TimeScale.convert(leap, "TAI")
    compare "timescale_convert.atomic", result
    compare "timescale_convert.atomic.text", EFS::DateTime::TimeScale.to_s(result)
  end

  def test_elapsed
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    leap = EFS::DateTime::TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    compare "timescale_elapsed", EFS::DateTime::TimeScale.elapsed(leap, utc)
  end

  def test_elapsed_contexts
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    leap = EFS::DateTime::TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    context = {"utc_date" => 20170101, "dut1" => 0.59072865}
    ut1 = EFS::DateTime::TimeScale.convert(utc, "UT1", context)
    leap_context = {"utc_date" => 20161231, "dut1" => -0.40871789}
    previous_ut1 = EFS::DateTime::TimeScale.convert(leap, "UT1", leap_context)
    compare "timescale_elapsed.contexts", EFS::DateTime::TimeScale.elapsed(previous_ut1, ut1, leap_context, context)
  end

  def test_tai_minus_utc
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    compare "timescale_tai_minus_utc", EFS::DateTime::TimeScale.tai_minus_utc(utc)
  end

  def test_tai_minus_utc_leap
    leap = EFS::DateTime::TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    compare "timescale_tai_minus_utc.leap", EFS::DateTime::TimeScale.tai_minus_utc(leap)
  end

  def test_ut1_minus_utc
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    context = {"utc_date" => 20170101, "dut1" => 0.59072865}
    compare "timescale_ut1_minus_utc", EFS::DateTime::TimeScale.ut1_minus_utc(utc, context)
  end

  def test_tt_minus_ut1
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    context = {"utc_date" => 20170101, "dut1" => 0.59072865}
    compare "timescale_tt_minus_ut1", EFS::DateTime::TimeScale.tt_minus_ut1(utc, context)
  end

  def test_seconds_of_day
    leap = EFS::DateTime::TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    compare "timescale_seconds_of_day", EFS::DateTime::TimeScale.seconds_of_day(leap)
  end

  def test_utc_day_length
    leap = EFS::DateTime::TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    compare "timescale_utc_day_length", EFS::DateTime::TimeScale.utc_day_length(leap)
  end

  def test_utc_day_length_normal
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    compare "timescale_utc_day_length.normal", EFS::DateTime::TimeScale.utc_day_length(utc)
  end

  def test_julian_date
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    compare "timescale_julian_date", EFS::DateTime::TimeScale.julian_date(utc, "MJD")
  end

  def test_julian_date_leap
    leap = EFS::DateTime::TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    compare "timescale_julian_date.leap", EFS::DateTime::TimeScale.julian_date(leap)
  end

  def test_from_julian_date
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    jd = EFS::DateTime::TimeScale.julian_date(utc, "MJD")
    result = EFS::DateTime::TimeScale.from_julian_date(jd)
    compare "timescale_from_julian_date", result
    compare "timescale_from_julian_date.text", EFS::DateTime::TimeScale.to_s(result)
  end

  def test_from_julian_date_leap
    leap = EFS::DateTime::TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    leap_jd = EFS::DateTime::TimeScale.julian_date(leap)
    result = EFS::DateTime::TimeScale.from_julian_date(leap_jd)
    compare "timescale_from_julian_date.leap", result
    compare "timescale_from_julian_date.leap.text", EFS::DateTime::TimeScale.to_s(result)
  end

  def test_julian_centuries
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    tt = EFS::DateTime::TimeScale.convert(utc, "TT")
    compare "timescale_julian_centuries", EFS::DateTime::TimeScale.julian_centuries(tt)
  end

  def test_seconds_since_j2000
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    compare "timescale_seconds_since_j2000", EFS::DateTime::TimeScale.seconds_since_j2000(utc)
  end

  def test_seconds_since_j2000_split
    before = EFS::DateTime::TimeScale.make("TT", 2000, 1, 1, 11, 59, 59, 999999999)
    compare "timescale_seconds_since_j2000.split", EFS::DateTime::TimeScale.seconds_since_j2000(before, nil, true)
  end

  def test_from_seconds_since_j2000
    result = EFS::DateTime::TimeScale.from_seconds_since_j2000(0, "UTC")
    compare "timescale_from_seconds_since_j2000", result
    compare "timescale_from_seconds_since_j2000.text", EFS::DateTime::TimeScale.to_s(result)
  end

  def test_from_seconds_since_j2000_split
    result = EFS::DateTime::TimeScale.from_seconds_since_j2000([-1, 999999999])
    compare "timescale_from_seconds_since_j2000.split", result
    compare "timescale_from_seconds_since_j2000.split.text", EFS::DateTime::TimeScale.to_s(result)
  end

  def test_gps_week
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    compare "timescale_gps_week", EFS::DateTime::TimeScale.gps_week(utc)
  end

  def test_gps_week_rollover
    rollover = EFS::DateTime::TimeScale.make("UTC", 2019, 4, 7, 0, 0, 0, 1)
    compare "timescale_gps_week.rollover", EFS::DateTime::TimeScale.gps_week(rollover)
  end

  def test_from_gps_week
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    week = EFS::DateTime::TimeScale.gps_week(utc)
    result = EFS::DateTime::TimeScale.from_gps_week(week)
    compare "timescale_from_gps_week", result
    compare "timescale_from_gps_week.text", EFS::DateTime::TimeScale.to_s(result)
  end

  def test_from_gps_week_rollover
    result = EFS::DateTime::TimeScale.from_gps_week([2048, 18000000001])
    compare "timescale_from_gps_week.rollover", result
    compare "timescale_from_gps_week.rollover.text", EFS::DateTime::TimeScale.to_s(result)
  end

  def test_tdb_minus_tt
    utc = EFS::DateTime::TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    tt = EFS::DateTime::TimeScale.convert(utc, "TT")
    compare "timescale_tdb_minus_tt", EFS::DateTime::TimeScale.tdb_minus_tt(tt)
  end
end
