# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : time_scale.py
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

from pathlib import Path
import sys

if "efs" not in sys.modules:
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "build/python"))
import efs

# Example datetime_timescale_scale_from_string
# Resolve a scale identifier or alias to its canonical string.

result = efs.DateTime.TimeScale.scale_from_string("TDT")
print(result)  # => TT

# Example datetime_timescale_scale_name
# Return the canonical time scale name.

result = efs.DateTime.TimeScale.scale_name("TT")
print(result)  # => TT

# Example datetime_timescale_make
# Construct an epoch with scale, integer stamp and leap_second fields. Omitted time fields
# default to zero.

result = efs.DateTime.TimeScale.make("UTC", 2016, 12, 31, 23, 59, 60, 123456789)
print(efs.DateTime.TimeScale.to_s(result))  # => 2016-12-31T23:59:60.123456789Z

# Example datetime_timescale_parse
# Parse calendar text into a scale-tagged epoch. UTC leap seconds preserve their label.

result = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
print(efs.DateTime.TimeScale.to_s(result))  # => 2017-01-01T12:00:00.000000000Z

# Example datetime_timescale_to_s
# Format an epoch with all nine fractional digits and a Z suffix for UTC.

leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = efs.DateTime.TimeScale.to_s(leap)
print(result)  # => 2016-12-31T23:59:60.123456789Z

# Example datetime_timescale_convert
# Convert the instant to another clock. UT1 requires a context with dated DUT1 in seconds.

utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
# Supply the observed UT1 minus UTC offset in seconds for this UTC date.
context = {"utc_date": 20170101, "dut1": 0.59072865}
result = efs.DateTime.TimeScale.convert(utc, "UT1", context)
print(efs.DateTime.TimeScale.to_s(result))  # => 2017-01-01T12:00:00.590728650

# Convert the inserted UTC second to the continuous TAI clock.
leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = efs.DateTime.TimeScale.convert(leap, "TAI")
print(efs.DateTime.TimeScale.to_s(result))  # => 2017-01-01T00:00:36.123456789

# Example datetime_timescale_elapsed
# Return elapsed SI time as [floor seconds, nanosecond remainder]. An optional fourth argument
# supplies a distinct end context.

utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = efs.DateTime.TimeScale.elapsed(leap, utc)
print(result[0])  # => 43200
print(result[1])  # => 876543211

# Use separate DUT1 samples for the two UT1 dates. The SI interval matches the UTC calculation.
# Supply the observed UT1 minus UTC offset in seconds for this UTC date.
context = {"utc_date": 20170101, "dut1": 0.59072865}
# Use UT1 for Earth rotation.
ut1 = efs.DateTime.TimeScale.convert(utc, "UT1", context)
leap_context = {"utc_date": 20161231, "dut1": -0.40871789}
previous_ut1 = efs.DateTime.TimeScale.convert(leap, "UT1", leap_context)
result = efs.DateTime.TimeScale.elapsed(previous_ut1, ut1, leap_context, context)
print(result[0])  # => 43200
print(result[1])  # => 876543211

# Example datetime_timescale_tai_minus_utc
# Return the atomic offset in seconds, including historical fractional drift.

utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
result = efs.DateTime.TimeScale.tai_minus_utc(utc)
print(format(result, ".6f"))  # => 37.000000

# The old offset still applies during the inserted second.
leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = efs.DateTime.TimeScale.tai_minus_utc(leap)
print(format(result, ".6f"))  # => 36.000000

# Example datetime_timescale_ut1_minus_utc
# Return DUT1 in seconds using the dated correction or daily interpolation.

utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
# Supply the observed UT1 minus UTC offset in seconds for this UTC date.
context = {"utc_date": 20170101, "dut1": 0.59072865}
result = efs.DateTime.TimeScale.ut1_minus_utc(utc, context)
print(format(result, ".12f"))  # => 0.590728650000

# Example datetime_timescale_tt_minus_ut1
# Return terrestrial time minus Earth rotation time in seconds. Supply dated DUT1.

utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
# Supply the observed UT1 minus UTC offset in seconds for this UTC date.
context = {"utc_date": 20170101, "dut1": 0.59072865}
result = efs.DateTime.TimeScale.tt_minus_ut1(utc, context)
print(format(result, ".6f"))  # => 68.593271

# Example datetime_timescale_seconds_of_day
# Return labeled seconds since midnight, including a possible UTC leap second.

leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = efs.DateTime.TimeScale.seconds_of_day(leap)
print(format(result, ".6f"))  # => 86400.123457

# Example datetime_timescale_utc_day_length
# Return the length of this UTC date in labeled seconds.

leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = efs.DateTime.TimeScale.utc_day_length(leap)
print(format(result, ".6f"))  # => 86401.000000

# Compare the next ordinary UTC day with the day containing the leap second.
utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
result = efs.DateTime.TimeScale.utc_day_length(utc)
print(format(result, ".6f"))  # => 86400.000000

# Example datetime_timescale_julian_date
# Return a split Julian date with scale, origin, integer day and fraction. Origin defaults to JD
# and may be MJD.

utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
result = efs.DateTime.TimeScale.julian_date(utc, "MJD")
print(result["day"])  # => 57754
print(format(result["fraction"], ".12f"))  # => 0.500000000000

# Use the default noon-based JD origin on a UTC day with 86,401 seconds.
leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = efs.DateTime.TimeScale.julian_date(leap)
print(result["day"])  # => 2457754
print(format(result["fraction"], ".12f"))  # => 0.499989854941

# Example datetime_timescale_from_julian_date
# Decode the split Julian date returned by julian_date without changing clocks.

utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
jd = efs.DateTime.TimeScale.julian_date(utc, "MJD")
result = efs.DateTime.TimeScale.from_julian_date(jd)
print(efs.DateTime.TimeScale.to_s(result))  # => 2017-01-01T12:00:00.000000000Z

# Recover the inserted UTC second from both parts of its Julian date.
leap = efs.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
leap_jd = efs.DateTime.TimeScale.julian_date(leap)
result = efs.DateTime.TimeScale.from_julian_date(leap_jd)
print(efs.DateTime.TimeScale.to_s(result))  # => 2016-12-31T23:59:60.123456789Z

# Example datetime_timescale_julian_centuries
# Compute Julian centuries of 36525 days from JD 2451545 in the given scale.

utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
# Convert UTC to terrestrial time.
tt = efs.DateTime.TimeScale.convert(utc, "TT")
result = efs.DateTime.TimeScale.julian_centuries(tt)
print(format(result, ".12f"))  # => 0.170020555804

# Example datetime_timescale_seconds_since_j2000
# Measure SI seconds since noon TT on January 1, 2000. Pass true for split to get [floor
# seconds, nanosecond remainder].

utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
result = efs.DateTime.TimeScale.seconds_since_j2000(utc)
print(format(result, ".6f"))  # => 536544069.184000

# Represent one nanosecond before J2000 as floor seconds and a positive remainder.
before = efs.DateTime.TimeScale.make("TT", 2000, 1, 1, 11, 59, 59, 999999999)
result = efs.DateTime.TimeScale.seconds_since_j2000(before, None, True)
print(result[0])  # => -1
print(result[1])  # => 999999999

# Example datetime_timescale_from_seconds_since_j2000
# Decode signed seconds or [floor seconds, nanosecond remainder] from J2000. The target defaults
# to TT.

result = efs.DateTime.TimeScale.from_seconds_since_j2000(0, "UTC")
print(efs.DateTime.TimeScale.to_s(result))  # => 2000-01-01T11:58:55.816000000Z

# Decode one nanosecond before J2000 in the default TT scale.
result = efs.DateTime.TimeScale.from_seconds_since_j2000([-1, 999999999])
print(efs.DateTime.TimeScale.to_s(result))  # => 2000-01-01T11:59:59.999999999

# Example datetime_timescale_gps_week
# Return [full GPS week, nanoseconds of week] without ten-bit truncation.

utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
result = efs.DateTime.TimeScale.gps_week(utc)
print(result[0])  # => 1930
print(result[1])  # => 43218000000000

# Preserve the full week and nanoseconds of week across the 2019 GPS counter rollover.
rollover = efs.DateTime.TimeScale.make("UTC", 2019, 4, 7, 0, 0, 0, 1)
result = efs.DateTime.TimeScale.gps_week(rollover)
print(result[0])  # => 2048
print(result[1])  # => 18000000001

# Example datetime_timescale_from_gps_week
# Decode a pair of full GPS week and nanoseconds of week into a GPS epoch.

utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
week = efs.DateTime.TimeScale.gps_week(utc)
result = efs.DateTime.TimeScale.from_gps_week(week)
print(efs.DateTime.TimeScale.to_s(result))  # => 2017-01-01T12:00:18.000000000

# Decode a post-rollover GPS reading without losing the final nanosecond.
result = efs.DateTime.TimeScale.from_gps_week([2048, 18000000001])
print(efs.DateTime.TimeScale.to_s(result))  # => 2019-04-07T00:00:18.000000001

# Example datetime_timescale_tdb_minus_tt
# Evaluate geocentric TDB minus TT in seconds at a TT epoch.

utc = efs.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
# Convert UTC to terrestrial time.
tt = efs.DateTime.TimeScale.convert(utc, "TT")
result = efs.DateTime.TimeScale.tdb_minus_tt(tt)
print(format(result, ".15f"))  # => -0.000034860072490
