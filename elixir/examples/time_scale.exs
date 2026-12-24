# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : time_scale.exs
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

# Example datetime_timescale_scale_from_string
# Resolve a scale identifier or alias to its canonical string.

result = EFS.DateTime.TimeScale.scale_from_string("TDT")
IO.puts(result)  # => TT

# Example datetime_timescale_scale_name
# Return the canonical time scale name.

result = EFS.DateTime.TimeScale.scale_name("TT")
IO.puts(result)  # => TT

# Example datetime_timescale_make
# Construct an epoch with scale, integer stamp and leap_second fields. Omitted time fields
# default to zero.

result = EFS.DateTime.TimeScale.make("UTC", 2016, 12, 31, 23, 59, 60, 123456789)
IO.puts(EFS.DateTime.TimeScale.to_s(result))  # => 2016-12-31T23:59:60.123456789Z

# Example datetime_timescale_parse
# Parse calendar text into a scale-tagged epoch. UTC leap seconds preserve their label.

result = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
IO.puts(EFS.DateTime.TimeScale.to_s(result))  # => 2017-01-01T12:00:00.000000000Z

# Example datetime_timescale_to_s
# Format an epoch with all nine fractional digits and a Z suffix for UTC.

leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = EFS.DateTime.TimeScale.to_s(leap)
IO.puts(result)  # => 2016-12-31T23:59:60.123456789Z

# Example datetime_timescale_convert
# Convert the instant to another clock. UT1 requires a context with dated DUT1 in seconds.

utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
# Supply the observed UT1 minus UTC offset in seconds for this UTC date.
context = %{"utc_date" => 20170101, "dut1" => 0.59072865}
result = EFS.DateTime.TimeScale.convert(utc, "UT1", context)
IO.puts(EFS.DateTime.TimeScale.to_s(result))  # => 2017-01-01T12:00:00.590728650

# Convert the inserted UTC second to the continuous TAI clock.
leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = EFS.DateTime.TimeScale.convert(leap, "TAI")
IO.puts(EFS.DateTime.TimeScale.to_s(result))  # => 2017-01-01T00:00:36.123456789

# Example datetime_timescale_elapsed
# Return elapsed SI time as [floor seconds, nanosecond remainder]. An optional fourth argument
# supplies a distinct end context.

utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = EFS.DateTime.TimeScale.elapsed(leap, utc)
IO.puts(Enum.at(result, 0))  # => 43200
IO.puts(Enum.at(result, 1))  # => 876543211

# Use separate DUT1 samples for the two UT1 dates. The SI interval matches the UTC calculation.
# Supply the observed UT1 minus UTC offset in seconds for this UTC date.
context = %{"utc_date" => 20170101, "dut1" => 0.59072865}
# Use UT1 for Earth rotation.
ut1 = EFS.DateTime.TimeScale.convert(utc, "UT1", context)
leap_context = %{"utc_date" => 20161231, "dut1" => -0.40871789}
previous_ut1 = EFS.DateTime.TimeScale.convert(leap, "UT1", leap_context)
result = EFS.DateTime.TimeScale.elapsed(previous_ut1, ut1, leap_context, context)
IO.puts(Enum.at(result, 0))  # => 43200
IO.puts(Enum.at(result, 1))  # => 876543211

# Example datetime_timescale_tai_minus_utc
# Return the atomic offset in seconds, including historical fractional drift.

utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
result = EFS.DateTime.TimeScale.tai_minus_utc(utc)
IO.puts(:erlang.float_to_binary(result, decimals: 6))  # => 37.000000

# The old offset still applies during the inserted second.
leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = EFS.DateTime.TimeScale.tai_minus_utc(leap)
IO.puts(:erlang.float_to_binary(result, decimals: 6))  # => 36.000000

# Example datetime_timescale_ut1_minus_utc
# Return DUT1 in seconds using the dated correction or daily interpolation.

utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
# Supply the observed UT1 minus UTC offset in seconds for this UTC date.
context = %{"utc_date" => 20170101, "dut1" => 0.59072865}
result = EFS.DateTime.TimeScale.ut1_minus_utc(utc, context)
IO.puts(:erlang.float_to_binary(result, decimals: 12))  # => 0.590728650000

# Example datetime_timescale_tt_minus_ut1
# Return terrestrial time minus Earth rotation time in seconds. Supply dated DUT1.

utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
# Supply the observed UT1 minus UTC offset in seconds for this UTC date.
context = %{"utc_date" => 20170101, "dut1" => 0.59072865}
result = EFS.DateTime.TimeScale.tt_minus_ut1(utc, context)
IO.puts(:erlang.float_to_binary(result, decimals: 6))  # => 68.593271

# Example datetime_timescale_seconds_of_day
# Return labeled seconds since midnight, including a possible UTC leap second.

leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = EFS.DateTime.TimeScale.seconds_of_day(leap)
IO.puts(:erlang.float_to_binary(result, decimals: 6))  # => 86400.123457

# Example datetime_timescale_utc_day_length
# Return the length of this UTC date in labeled seconds.

leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = EFS.DateTime.TimeScale.utc_day_length(leap)
IO.puts(:erlang.float_to_binary(result, decimals: 6))  # => 86401.000000

# Compare the next ordinary UTC day with the day containing the leap second.
utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
result = EFS.DateTime.TimeScale.utc_day_length(utc)
IO.puts(:erlang.float_to_binary(result, decimals: 6))  # => 86400.000000

# Example datetime_timescale_julian_date
# Return a split Julian date with scale, origin, integer day and fraction. Origin defaults to JD
# and may be MJD.

utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
result = EFS.DateTime.TimeScale.julian_date(utc, "MJD")
IO.puts(result["day"])  # => 57754
IO.puts(:erlang.float_to_binary(result["fraction"], decimals: 12))  # => 0.500000000000

# Use the default noon-based JD origin on a UTC day with 86,401 seconds.
leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
result = EFS.DateTime.TimeScale.julian_date(leap)
IO.puts(result["day"])  # => 2457754
IO.puts(:erlang.float_to_binary(result["fraction"], decimals: 12))  # => 0.499989854941

# Example datetime_timescale_from_julian_date
# Decode the split Julian date returned by julian_date without changing clocks.

utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
jd = EFS.DateTime.TimeScale.julian_date(utc, "MJD")
result = EFS.DateTime.TimeScale.from_julian_date(jd)
IO.puts(EFS.DateTime.TimeScale.to_s(result))  # => 2017-01-01T12:00:00.000000000Z

# Recover the inserted UTC second from both parts of its Julian date.
leap = EFS.DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")
leap_jd = EFS.DateTime.TimeScale.julian_date(leap)
result = EFS.DateTime.TimeScale.from_julian_date(leap_jd)
IO.puts(EFS.DateTime.TimeScale.to_s(result))  # => 2016-12-31T23:59:60.123456789Z

# Example datetime_timescale_julian_centuries
# Compute Julian centuries of 36525 days from JD 2451545 in the given scale.

utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
# Convert UTC to terrestrial time.
tt = EFS.DateTime.TimeScale.convert(utc, "TT")
result = EFS.DateTime.TimeScale.julian_centuries(tt)
IO.puts(:erlang.float_to_binary(result, decimals: 12))  # => 0.170020555804

# Example datetime_timescale_seconds_since_j2000
# Measure SI seconds since noon TT on January 1, 2000. Pass true for split to get [floor
# seconds, nanosecond remainder].

utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
result = EFS.DateTime.TimeScale.seconds_since_j2000(utc)
IO.puts(:erlang.float_to_binary(result, decimals: 6))  # => 536544069.184000

# Represent one nanosecond before J2000 as floor seconds and a positive remainder.
before = EFS.DateTime.TimeScale.make("TT", 2000, 1, 1, 11, 59, 59, 999999999)
result = EFS.DateTime.TimeScale.seconds_since_j2000(before, nil, true)
IO.puts(Enum.at(result, 0))  # => -1
IO.puts(Enum.at(result, 1))  # => 999999999

# Example datetime_timescale_from_seconds_since_j2000
# Decode signed seconds or [floor seconds, nanosecond remainder] from J2000. The target defaults
# to TT.

result = EFS.DateTime.TimeScale.from_seconds_since_j2000(0, "UTC")
IO.puts(EFS.DateTime.TimeScale.to_s(result))  # => 2000-01-01T11:58:55.816000000Z

# Decode one nanosecond before J2000 in the default TT scale.
result = EFS.DateTime.TimeScale.from_seconds_since_j2000([-1, 999999999])
IO.puts(EFS.DateTime.TimeScale.to_s(result))  # => 2000-01-01T11:59:59.999999999

# Example datetime_timescale_gps_week
# Return [full GPS week, nanoseconds of week] without ten-bit truncation.

utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
result = EFS.DateTime.TimeScale.gps_week(utc)
IO.puts(Enum.at(result, 0))  # => 1930
IO.puts(Enum.at(result, 1))  # => 43218000000000

# Preserve the full week and nanoseconds of week across the 2019 GPS counter rollover.
rollover = EFS.DateTime.TimeScale.make("UTC", 2019, 4, 7, 0, 0, 0, 1)
result = EFS.DateTime.TimeScale.gps_week(rollover)
IO.puts(Enum.at(result, 0))  # => 2048
IO.puts(Enum.at(result, 1))  # => 18000000001

# Example datetime_timescale_from_gps_week
# Decode a pair of full GPS week and nanoseconds of week into a GPS epoch.

utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
week = EFS.DateTime.TimeScale.gps_week(utc)
result = EFS.DateTime.TimeScale.from_gps_week(week)
IO.puts(EFS.DateTime.TimeScale.to_s(result))  # => 2017-01-01T12:00:18.000000000

# Decode a post-rollover GPS reading without losing the final nanosecond.
result = EFS.DateTime.TimeScale.from_gps_week([2048, 18000000001])
IO.puts(EFS.DateTime.TimeScale.to_s(result))  # => 2019-04-07T00:00:18.000000001

# Example datetime_timescale_tdb_minus_tt
# Evaluate geocentric TDB minus TT in seconds at a TT epoch.

utc = EFS.DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")
# Convert UTC to terrestrial time.
tt = EFS.DateTime.TimeScale.convert(utc, "TT")
result = EFS.DateTime.TimeScale.tdb_minus_tt(tt)
IO.puts(:erlang.float_to_binary(result, decimals: 15))  # => -0.000034860072490
