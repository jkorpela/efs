# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : test_time_scale.exs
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

Code.require_file("test_helper.exs", __DIR__)

defmodule EFS.TestTimeScale do
  use ExUnit.Case

  test "method coverage" do
    EFS.Oracle.check_method_coverage(__MODULE__, "timescale")
  end

  test "scale_from_string" do
    EFS.Oracle.compare("timescale_scale_from_string", EFS.DateTime.TimeScale.scale_from_string("TDT"))
  end

  test "scale_name" do
    EFS.Oracle.compare("timescale_scale_name", EFS.DateTime.TimeScale.scale_name("TT"))
  end

  test "make" do
    result = EFS.DateTime.TimeScale.make("UTC", 2016, 12, 31, 23, 59, 60, 123456789)
    EFS.Oracle.compare("timescale_make", result)
    EFS.Oracle.compare("timescale_make.text", EFS.DateTime.TimeScale.to_s(result))
  end

  test "parse" do
    result = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    EFS.Oracle.compare("timescale_parse", result)
    EFS.Oracle.compare("timescale_parse.text", EFS.DateTime.TimeScale.to_s(result))
  end

  test "to_s" do
    leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    EFS.Oracle.compare("timescale_to_s", EFS.DateTime.TimeScale.to_s(leap))
  end

  test "convert" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    context = %{"utc_date" => 20170101, "dut1" => 0.59072865}
    result = EFS.DateTime.TimeScale.convert(utc, "UT1", context)
    EFS.Oracle.compare("timescale_convert", result)
    EFS.Oracle.compare("timescale_convert.text", EFS.DateTime.TimeScale.to_s(result))
  end

  test "convert_atomic" do
    leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    result = EFS.DateTime.TimeScale.convert(leap, "TAI")
    EFS.Oracle.compare("timescale_convert.atomic", result)
    EFS.Oracle.compare("timescale_convert.atomic.text", EFS.DateTime.TimeScale.to_s(result))
  end

  test "elapsed" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    EFS.Oracle.compare("timescale_elapsed", EFS.DateTime.TimeScale.elapsed(leap, utc))
  end

  test "elapsed_contexts" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    context = %{"utc_date" => 20170101, "dut1" => 0.59072865}
    ut1 = EFS.DateTime.TimeScale.convert(utc, "UT1", context)
    leap_context = %{"utc_date" => 20161231, "dut1" => -0.40871789}
    previous_ut1 = EFS.DateTime.TimeScale.convert(leap, "UT1", leap_context)
    EFS.Oracle.compare("timescale_elapsed.contexts", EFS.DateTime.TimeScale.elapsed(previous_ut1, ut1, leap_context, context))
  end

  test "tai_minus_utc" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    EFS.Oracle.compare("timescale_tai_minus_utc", EFS.DateTime.TimeScale.tai_minus_utc(utc))
  end

  test "tai_minus_utc_leap" do
    leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    EFS.Oracle.compare("timescale_tai_minus_utc.leap", EFS.DateTime.TimeScale.tai_minus_utc(leap))
  end

  test "ut1_minus_utc" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    context = %{"utc_date" => 20170101, "dut1" => 0.59072865}
    EFS.Oracle.compare("timescale_ut1_minus_utc", EFS.DateTime.TimeScale.ut1_minus_utc(utc, context))
  end

  test "tt_minus_ut1" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    context = %{"utc_date" => 20170101, "dut1" => 0.59072865}
    EFS.Oracle.compare("timescale_tt_minus_ut1", EFS.DateTime.TimeScale.tt_minus_ut1(utc, context))
  end

  test "seconds_of_day" do
    leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    EFS.Oracle.compare("timescale_seconds_of_day", EFS.DateTime.TimeScale.seconds_of_day(leap))
  end

  test "utc_day_length" do
    leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    EFS.Oracle.compare("timescale_utc_day_length", EFS.DateTime.TimeScale.utc_day_length(leap))
  end

  test "utc_day_length_normal" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    EFS.Oracle.compare("timescale_utc_day_length.normal", EFS.DateTime.TimeScale.utc_day_length(utc))
  end

  test "julian_date" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    EFS.Oracle.compare("timescale_julian_date", EFS.DateTime.TimeScale.julian_date(utc, "MJD"))
  end

  test "julian_date_leap" do
    leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    EFS.Oracle.compare("timescale_julian_date.leap", EFS.DateTime.TimeScale.julian_date(leap))
  end

  test "from_julian_date" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    jd = EFS.DateTime.TimeScale.julian_date(utc, "MJD")
    result = EFS.DateTime.TimeScale.from_julian_date(jd)
    EFS.Oracle.compare("timescale_from_julian_date", result)
    EFS.Oracle.compare("timescale_from_julian_date.text", EFS.DateTime.TimeScale.to_s(result))
  end

  test "from_julian_date_leap" do
    leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
    leap_jd = EFS.DateTime.TimeScale.julian_date(leap)
    result = EFS.DateTime.TimeScale.from_julian_date(leap_jd)
    EFS.Oracle.compare("timescale_from_julian_date.leap", result)
    EFS.Oracle.compare("timescale_from_julian_date.leap.text", EFS.DateTime.TimeScale.to_s(result))
  end

  test "julian_centuries" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    tt = EFS.DateTime.TimeScale.convert(utc, "TT")
    EFS.Oracle.compare("timescale_julian_centuries", EFS.DateTime.TimeScale.julian_centuries(tt))
  end

  test "seconds_since_j2000" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    EFS.Oracle.compare("timescale_seconds_since_j2000", EFS.DateTime.TimeScale.seconds_since_j2000(utc))
  end

  test "seconds_since_j2000_split" do
    before = EFS.DateTime.TimeScale.make("TT", 2000, 1, 1, 11, 59, 59, 999999999)
    EFS.Oracle.compare("timescale_seconds_since_j2000.split", EFS.DateTime.TimeScale.seconds_since_j2000(before, nil, true))
  end

  test "from_seconds_since_j2000" do
    result = EFS.DateTime.TimeScale.from_seconds_since_j2000(0, "UTC")
    EFS.Oracle.compare("timescale_from_seconds_since_j2000", result)
    EFS.Oracle.compare("timescale_from_seconds_since_j2000.text", EFS.DateTime.TimeScale.to_s(result))
  end

  test "from_seconds_since_j2000_split" do
    result = EFS.DateTime.TimeScale.from_seconds_since_j2000([-1, 999999999])
    EFS.Oracle.compare("timescale_from_seconds_since_j2000.split", result)
    EFS.Oracle.compare("timescale_from_seconds_since_j2000.split.text", EFS.DateTime.TimeScale.to_s(result))
  end

  test "gps_week" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    EFS.Oracle.compare("timescale_gps_week", EFS.DateTime.TimeScale.gps_week(utc))
  end

  test "gps_week_rollover" do
    rollover = EFS.DateTime.TimeScale.make("UTC", 2019, 4, 7, 0, 0, 0, 1)
    EFS.Oracle.compare("timescale_gps_week.rollover", EFS.DateTime.TimeScale.gps_week(rollover))
  end

  test "from_gps_week" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    week = EFS.DateTime.TimeScale.gps_week(utc)
    result = EFS.DateTime.TimeScale.from_gps_week(week)
    EFS.Oracle.compare("timescale_from_gps_week", result)
    EFS.Oracle.compare("timescale_from_gps_week.text", EFS.DateTime.TimeScale.to_s(result))
  end

  test "from_gps_week_rollover" do
    result = EFS.DateTime.TimeScale.from_gps_week([2048, 18000000001])
    EFS.Oracle.compare("timescale_from_gps_week.rollover", result)
    EFS.Oracle.compare("timescale_from_gps_week.rollover.text", EFS.DateTime.TimeScale.to_s(result))
  end

  test "tdb_minus_tt" do
    utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
    tt = EFS.DateTime.TimeScale.convert(utc, "TT")
    EFS.Oracle.compare("timescale_tdb_minus_tt", EFS.DateTime.TimeScale.tdb_minus_tt(tt))
  end
end
