/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSTimeScale.hpp
* Date    : 12/21/2026
* Author  : Juha Korpela
*
* SPDX-License-Identifier: MIT
*
*******************************************************************************
*
* This software is licensed under the MIT License. Permission is granted to
* use, copy, modify, merge, publish, distribute, sublicense, and sell copies
* of this software, subject to the terms and conditions of the MIT License.
* All copies or substantial portions of this software must retain the
* copyright and permission notices. For the full license text, see the
* accompanying LICENSE file or visit https://opensource.org/license/mit.
*
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
* AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
* OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
* THE SOFTWARE.
*
******************************************************************************/

/// @file EFSTimeScale.hpp
/// @brief Astronomical clock readings, Julian dates and physical intervals.

#pragma once

#include <EFSDateTime.hpp>

#include <optional>
#include <span>
#include <string_view>

namespace EFS::DateTime::TimeScale {

/// GPS denotes the continuous nominal GPS clock, starting on 1980-01-06.
enum class Scale { Unspecified, UTC, TAI, TT, UT1, TCG, TDB, TCB, GPS };

/// A reading in its original scale. During UTC 23:59:60 the packed clock holds
/// 23:59:59 with the same fraction. Keep the flag with the timestamp.
struct Epoch {
	Scale scale = Scale::Unspecified;
	TimeStamp stamp = INVALID_DATETIME;
	bool leap_second = false;

	bool operator==(const Epoch &) const = default;
};

/// A future UTC adjustment effective at the start of a Gregorian month.
struct LeapSecond {
	int yyyymmdd;
	int tai_minus_utc; ///< New integral offset in seconds.
};

/// The built-in history begins in 1960. Extensions require a new version and
/// an explicit inclusive validity date. The caller owns the extension records.
struct LeapHistory {
	std::string_view version = "IERS Bulletin C 72";
	int valid_through = 20270101;
	std::span<const LeapSecond> additions{};
};

/// Provenance of the supplied Earth rotation correction.
enum class Quality { Observed, Predicted, Approximate };

/// DUT1 in seconds at the event on utc_date (YYYYMMDD). If the optional next
/// value is present, both samples must be midnight values on consecutive
/// UTC dates. Interpolation removes any discontinuity at the intervening leap.
struct EarthOrientation {
	int utc_date;
	double dut1;
	Quality quality;
	std::string_view version;
	std::optional<double> next_dut1{};
};

/// All corrections refer to the event being converted. No files or global
/// clocks are consulted. The caller owns any referenced data and version text.
struct Context {
	LeapHistory history{};
	std::optional<EarthOrientation> earth{};
	/// TDB minus TT in seconds from an external model for this event and site.
	/// Absent a correction, use the built-in geocentric model.
	std::optional<double> tdb_minus_tt{};
};

/// SI duration normalized to whole floor seconds and a nonnegative remainder.
struct Interval {
	std::int64_t seconds;
	int nanoseconds;

	bool operator==(const Interval &) const = default;
};

/// JD starts at noon. MJD starts at midnight and equals JD minus 2400000.5.
enum class Origin { JD, MJD };

/// Keep the integer day and fraction separate. A UTC fraction uses the actual
/// length of its labeled date, including any inserted or deleted seconds.
struct JulianDate {
	Scale scale;
	Origin origin;
	int day;
	double fraction; ///< In [0,1).
};

/// Full GPS week with no rollover truncation. The first week is zero.
struct GpsWeek {
	int week;
	std::int64_t nanoseconds_of_week;
};

/// Parse an explicit scale identifier. TDT and GPST alias TT and GPS.
/// Mission clocks, sidereal angles and ambiguous names raise Error.
Scale scale_from_string(std::string_view name);

/// Return the canonical name of a supported scale.
std::string_view scale_name(Scale scale);

/// Construct a nanosecond reading. Only UTC accepts a valid second 60.
Epoch make(Scale scale, int year, int month, int day, int hour = 0, int minute = 0, int second = 0,
           int nanosecond = 0, const Context &context = {});

/// Parse YYYYMMDD or YYYY-MM-DD with optional Thh:mm:ss, up to nine
/// fractional digits and an optional UTC-only Z suffix.
Epoch parse(Scale scale, std::string_view text, const Context &context = {});

/// Format an ISO calendar reading with nine fractional digits. Only UTC has a Z suffix.
std::string to_s(Epoch reading, const Context &context = {});

/// Convert between scales. UT1 requires a dated Earth orientation correction.
/// UTC requires supported leap history. Missing inputs and overflow raise Error.
Epoch convert(Epoch reading, Scale target, const Context &context = {});

/// Signed elapsed SI time from start to end, measured on the TAI timeline.
Interval elapsed(Epoch start, Epoch end, const Context &context = {});

/// Use distinct DUT1 values or ephemeris corrections at the two endpoints.
Interval elapsed(Epoch start, Epoch end, const Context &start_context, const Context &end_context);

/// Geocentric TDB minus TT in seconds for a terrestrial time epoch.
double tdb_minus_tt(Epoch tt);

/// Return TAI minus UTC in seconds at a UTC reading, including pre-1972 drift.
double tai_minus_utc(Epoch utc, const Context &context = {});

/// Interpolated UT1 minus UTC in seconds, accounting for any UTC step.
double ut1_minus_utc(Epoch utc, const Context &context);

/// Return TT minus UT1 in seconds at a UTC reading.
double tt_minus_ut1(Epoch utc, const Context &context = {});

/// Seconds from the start of the labeled day, including UTC second 60.
double seconds_of_day(Epoch reading, const Context &context = {});

/// Length of the UTC date in labeled seconds, including any leap adjustment.
double utc_day_length(Epoch utc, const Context &context = {});

/// Encode a reading without changing its time scale.
JulianDate julian_date(Epoch reading, Origin origin = Origin::JD, const Context &context = {});

/// Decode a split Julian date without changing its time scale.
Epoch from_julian_date(JulianDate date, const Context &context = {});

/// Centuries of 36525 days from JD 2451545.0 in the specified scale.
double julian_centuries(Epoch reading, const Context &context = {});

/// Signed elapsed SI seconds from 2000-01-01 12:00:00 TT. Convert the
/// input to TT first, with UTC history and DUT1 as required.
long double seconds_since_j2000(Epoch reading, const Context &context = {});

/// Resolve SI seconds from J2000 TT to an epoch in the requested scale.
/// Rounds to the nearest nanosecond before converting from TT.
Epoch from_seconds_since_j2000(long double seconds, Scale target = Scale::TT,
                               const Context &context = {});

/// Convert the instant to a full GPS week and nanosecond offset.
GpsWeek gps_week(Epoch reading, const Context &context = {});

/// Decode a full GPS week. Resolve truncated week numbers before calling.
Epoch from_gps_week(GpsWeek value);

} // namespace EFS::DateTime::TimeScale
