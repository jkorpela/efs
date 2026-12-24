/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSTimeScaleExample.cpp
* Date    : 12/22/2026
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

/// @file EFSTimeScaleExample.cpp
/// Convert a leap second and relate UTC, UT1, TT, Julian dates and GPS weeks.
#include "../EFSExampleChecks.hpp"
#include <EFSTimeScale.hpp>

int main() {
	namespace TS = EFS::DateTime::TimeScale;
	using enum TS::Scale;
	// Resolve an explicit scale supplied by an input file.
	const auto scale = TS::scale_from_string("UTC");
	// Preserve the inserted second and its fractional part.
	const auto leap = TS::parse(scale, "2008-12-31T23:59:60.700Z");
	// Convert a civil reading to atomic time before computing elapsed intervals.
	const auto atomic = TS::convert(leap, TAI);
	// Format the original timestamp, including the leap label.
	const auto original = TS::to_s(leap); // 2008-12-31T23:59:60.700000000Z
	// Keep the declared scale alongside the formatted clock value.
	const auto name = TS::scale_name(atomic.scale); // TAI
	// Format the TAI result for the same event.
	const auto converted = TS::to_s(atomic); // 2009-01-01T00:00:33.700000000
	// Read the offset still in effect during the inserted second.
	const auto dat = TS::tai_minus_utc(leap); // 33 seconds
	// Read seconds since the start of this 86,401-second UTC day.
	const auto clock = TS::seconds_of_day(leap); // 86400.7
	// Count the labeled seconds in this UTC date, including its leap second.
	const auto length = TS::utc_day_length(leap); // 86401
	// Construct the next midnight in UTC.
	const auto midnight = TS::make(UTC, 2009, 1, 1);
	// Count physical time remaining until midnight.
	const auto duration = TS::elapsed(leap, midnight); // 0 seconds and 300000000 ns
	check(dat == 33 && length == 86401 && clock == 86400.7 &&
	          duration == TS::Interval{0, 300000000} &&
	          converted == "2009-01-01T00:00:33.700000000",
	      "UTC leap conversion");

	// Associate a measured DUT1 with the date from SOFA section 4.4.
	TS::Context data;
	data.earth = TS::EarthOrientation{20060115, 0.3341, TS::Quality::Observed, "SOFA 4.4"};
	// Interpret the SOFA example in UTC.
	const auto event = TS::parse(UTC, "2006-01-15T21:24:37.5Z");
	// Convert the UTC reading to UT1 using DUT1.
	const auto rotation = TS::convert(event, UT1, data); // 21:24:37.834100 UT1
	// Derive terrestrial time using the fixed 32.184-second TAI offset.
	const auto terrestrial = TS::convert(event, TT); // 21:25:42.684 TT
	// Compare the rotation and terrestrial clock readings in seconds.
	const auto delta = TS::tt_minus_ut1(event, data); // 64.8499
	// Supply endpoint-specific corrections when comparing differently labeled observations.
	const auto same = TS::elapsed(rotation, terrestrial, data, {}); // 0 seconds
	// Preserve the split Julian date without losing fractional precision.
	const auto jd = TS::julian_date(rotation);
	// Decode the scale and both parts of the Julian date together.
	const auto recovered = TS::from_julian_date(jd);
	// Evaluate the difference between the geocentric TDB and TT readings in seconds.
	const auto correction = TS::tdb_minus_tt(terrestrial);
	check(std::abs(correction) < 0.002, "TDB minus TT");
	// Compute Julian centuries in TT since J2000.
	const auto centuries = TS::julian_centuries(terrestrial);
	// Count SI seconds from noon TT on January 1, 2000.
	const auto j2000 = TS::seconds_since_j2000(event); // 190632342.684
	// Recover UTC from the elapsed seconds using the applicable leap history.
	const auto from_origin = TS::from_seconds_since_j2000(j2000, UTC); // 2006-01-15T21:24:37.5Z
	check(std::abs(j2000 - 190632342.684L) < 1e-10L && from_origin == event, "J2000 seconds");
	// Obtain a full GPS week without a ten-bit rollover.
	const auto week = TS::gps_week(event);
	// Recover a continuous GPS reading from the week and offset.
	const auto gps = TS::from_gps_week(week);
	// Verify that GPS labels the same physical event.
	const auto back = TS::convert(gps, UTC);
	check(recovered == rotation && same == TS::Interval{0, 0} && back == event &&
	          std::abs(delta - 64.8499) < 1e-12,
	      "astronomical time");
	std::cout << "\nAstronomical time\n  " << original << " = " << converted << " " << name
	          << "\n  TT centuries from J2000 = " << centuries << '\n';
}
