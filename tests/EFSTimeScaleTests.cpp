/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSTimeScaleTests.cpp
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

/// @file EFSTimeScaleTests.cpp
/// @brief Published examples, leap boundaries, model inputs and scale round trips.

#include <EFSError.hpp>
#include <EFSTimeScale.hpp>

#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace TS = EFS::DateTime::TimeScale;
namespace D = EFS::DateTime;
using enum TS::Scale;

static void require(bool ok, const char *label) {
	if (!ok)
		throw std::runtime_error(label);
}

template <typename F> static void rejects(F call, const char *label) {
	try {
		call();
	} catch (const EFS::Error &) {
		return;
	}
	throw std::runtime_error(label);
}

// SOFA Time Scale and Calendar Tools, sections 4.2 and 4.4.
static void published_examples() {
	const auto leap = TS::parse(UTC, "2008-12-31T23:59:60.700Z");
	const auto atomic = TS::parse(TAI, "20090101T00:00:33.700");
	require(TS::convert(leap, TAI) == atomic && TS::convert(atomic, UTC) == leap,
	        "SOFA leap second");
	require(TS::to_s(leap) == "2008-12-31T23:59:60.700000000Z", "preserve UTC label");
	require(TS::seconds_of_day(leap) == 86400.7, "leap seconds of day");
	const auto event = TS::parse(UTC, "2006-01-15T21:24:37.5Z");
	TS::Context context;
	context.earth = TS::EarthOrientation{20060115, 0.3341, TS::Quality::Observed, "SOFA 4.4"};
	// Geocentric eraDtdb gives 0.00037246355418651473 seconds at this TT.
	require(TS::convert(event, TDB) == TS::make(TDB, 2006, 1, 15, 21, 25, 42, 684372464),
	        "geocentric TDB correction");
	// ERFA eraDtdb evaluated for the SOFA WGS84 site at sea level.
	context.tdb_minus_tt = 0.0003727942135960329;
	const std::array expected{TS::make(UT1, 2006, 1, 15, 21, 24, 37, 834100000),
	                          TS::make(TAI, 2006, 1, 15, 21, 25, 10, 500000000),
	                          TS::make(TT, 2006, 1, 15, 21, 25, 42, 684000000),
	                          TS::make(TCG, 2006, 1, 15, 21, 25, 43, 322690000),
	                          TS::make(TDB, 2006, 1, 15, 21, 25, 42, 684373000),
	                          TS::make(TCB, 2006, 1, 15, 21, 25, 56, 893952000)};
	for (const auto ref : expected) {
		const auto actual = TS::convert(event, ref.scale, context);
		require(actual.stamp + 500 >= ref.stamp && actual.stamp <= ref.stamp + 500,
		        "SOFA station reading");
		require(TS::convert(actual, UTC, context) == event, "SOFA station inverse");
	}
	require(std::abs(TS::tt_minus_ut1(event, context) - 64.8499) < 1e-12, "SOFA TT-UT1");
	// Astropy Time guide and Orekit AbsoluteDate examples.
	const auto epoch = TS::make(UTC, 2010, 1, 1);
	require(TS::convert(epoch, TAI) == TS::make(TAI, 2010, 1, 1, 0, 0, 34), "Astropy TAI");
	require(TS::convert(epoch, TT) == TS::make(TT, 2010, 1, 1, 0, 1, 6, 184000000), "Astropy TT");
	const auto start = TS::make(UTC, 2005, 12, 31, 23, 59, 59);
	const auto end = TS::make(UTC, 2006, 1, 1);
	require(TS::elapsed(start, end) == TS::Interval{2, 0}, "Orekit elapsed time");
	require(TS::elapsed(end, start) == TS::Interval{-2, 0}, "reverse elapsed time");
	require(TS::elapsed(epoch, TS::convert(epoch, TT)) == TS::Interval{0, 0}, "same instant");
	const auto reference = TS::make(TT, 1977, 1, 1, 0, 0, 32, 184000000);
	require(TS::convert(reference, TCG).stamp == reference.stamp, "TCG reference epoch");
	require(TS::convert({TCB, reference.stamp}, TDB).stamp == reference.stamp - 65500,
	        "TDB0 offset");
}

static void earth_rotation() {
	// IERS finals2000A.all, Bulletin A samples at MJD 57753 and 57754.
	TS::Context before, after;
	before.earth = TS::EarthOrientation{20161231, -0.4077601, TS::Quality::Observed,
	                                    "IERS A MJD 57753", 0.5912821};
	after.earth =
	    TS::EarthOrientation{20170101, 0.5912821, TS::Quality::Observed, "IERS A MJD 57754"};
	const auto leap = TS::make(UTC, 2016, 12, 31, 23, 59, 60, 999999999);
	const auto midnight = TS::make(UTC, 2017, 1, 1);
	const auto a = TS::convert(leap, UT1, before);
	const auto b = TS::convert(midnight, UT1, after);
	require(b.stamp == a.stamp + 1 && TS::convert(a, UTC, before) == leap,
	        "continuous UT1 across leap");
	require(TS::elapsed(a, b, before, after) == TS::Interval{0, 1},
	        "UT1 endpoints use separate EOP");
	require(TS::elapsed(midnight, leap) == TS::Interval{-1, 999999999}, "negative nanosecond");
	require(TS::tai_minus_utc(leap) == 36 && TS::tai_minus_utc(midnight) == 37, "DAT step");
	require(std::abs(TS::tt_minus_ut1(leap, before) - 68.5927179) < 1e-9 &&
	            std::abs(TS::tt_minus_ut1(midnight, after) - 68.5927179) < 1e-9,
	        "leap TT-UT1");
	const auto noon = TS::make(UTC, 2016, 12, 31, 12);
	require(std::abs(TS::tt_minus_ut1(noon, before) - (68.5917601 + 0.0009578 * 43200 / 86401)) <
	            1e-9,
	        "DUT1 interpolation must remove leap");
	rejects([&] { TS::convert(noon, UT1); }, "missing EOP");
	rejects([&] { TS::convert(a, TAI); }, "missing inverse EOP");
	rejects([&] { TS::convert(noon, UT1, after); }, "wrong EOP date");
	rejects([&] { TS::convert(b, UTC, before); }, "inverse outside EOP date");
	after.earth->dut1 = -1.25;
	after.earth->quality = TS::Quality::Predicted;
	require(TS::convert(midnight, UT1, after) == TS::make(UT1, 2016, 12, 31, 23, 59, 58, 750000000),
	        "negative DUT1 crossing midnight");
	after.earth->dut1 = std::numeric_limits<double>::quiet_NaN();
	rejects([&] { TS::convert(midnight, UT1, after); }, "nonfinite DUT1");
}

static void history() {
	const auto first = TS::make(UTC, 1960, 1, 1);
	require(TS::tai_minus_utc(first) == 0.943482, "UTC initial condition");
	const auto final = TS::make(UTC, 2027, 1, 1, 23, 59, 59, 999999999);
	const auto last_tai = TS::convert(final, TAI);
	require(TS::convert(last_tai, UTC) == final, "UTC horizon must apply to the UTC date");
	rejects([&] { TS::convert({TAI, last_tai.stamp + 1}, UTC); }, "TAI after UTC horizon");
	const auto fractional = TS::make(UTC, 1963, 10, 31, 23, 59, 60, 50000000);
	require(TS::convert(TS::convert(fractional, TAI), UTC) == fractional,
	        "fractional positive UTC step");
	rejects([] { TS::make(UTC, 1963, 10, 31, 23, 59, 60, 200000000); }, "fractional step overrun");
	const auto old = TS::make(UTC, 1961, 1, 1, 12);
	require(TS::tai_minus_utc(old) == 1.423466, "fractional UTC drift");
	require(TS::convert(TS::convert(old, TAI), UTC) == old, "drift round trip");
	require(TS::elapsed(TS::make(UTC, 1961, 1, 1), old) == TS::Interval{43200, 648000},
	        "drift interval");
	rejects([] { TS::make(UTC, 1959, 12, 31); }, "before UTC");
	rejects([] { TS::make(UTC, 1961, 7, 31, 23, 59, 59, 980000000); }, "negative historical step");
	rejects([] { TS::make(UTC, 2030, 1, 1); }, "expired leap table");
	rejects([] { TS::make(UTC, 2015, 12, 31, 23, 59, 60); }, "invented leap");
	rejects([] { TS::make(TAI, 2008, 12, 31, 23, 59, 60); }, "TAI second 60");
	rejects([] { TS::make(UTC, 2008, 12, 31, 12, 59, 60); }, "misplaced leap");
	const std::array rows{TS::LeapSecond{20280701, 38}, TS::LeapSecond{20290101, 37}};
	TS::Context synthetic;
	synthetic.history = {"synthetic signed steps", 20291231, rows};
	const auto extra = TS::parse(UTC, "2028-06-30T23:59:60Z", synthetic);
	require(TS::convert(TS::convert(extra, TAI, synthetic), UTC, synthetic) == extra,
	        "additional leap");
	rejects([&] { TS::parse(UTC, "2028-12-31T23:59:59Z", synthetic); }, "deleted UTC second");
	const auto prior = TS::parse(UTC, "2028-12-31T23:59:58Z", synthetic);
	const auto next = TS::parse(UTC, "2029-01-01Z", synthetic);
	require(TS::elapsed(prior, next, synthetic) == TS::Interval{1, 0}, "negative leap interval");
	require(TS::convert(TS::convert(next, TAI, synthetic), UTC, synthetic) == next,
	        "negative leap inverse");
	rejects([&] { TS::convert(extra, TAI); }, "history leaked across contexts");
}

static void representations() {
	const auto j2000 = TS::make(TT, 2000, 1, 1, 12);
	const auto jd = TS::julian_date(j2000);
	const auto mjd = TS::julian_date(j2000, TS::Origin::MJD);
	require(jd.scale == TT && jd.day == 2451545 && jd.fraction == 0 &&
	            TS::julian_centuries(j2000) == 0,
	        "J2000");
	require(mjd.day == 51544 && mjd.fraction == 0.5, "J2000 MJD");
	const auto first = TS::make(UTC, 1980, 1, 6);
	require(TS::convert(first, GPS).stamp == first.stamp, "GPS epoch");
	const auto week = TS::gps_week(TS::make(UTC, 2019, 4, 7, 0, 0, 0, 1));
	require(week.week == 2048 && week.nanoseconds_of_week == 18000000001LL, "GPS week rollover");
	require(TS::from_gps_week(week) == TS::make(GPS, 2019, 4, 7, 0, 0, 18, 1),
	        "GPS full week inverse");
	rejects([] { TS::gps_week(TS::make(UTC, 1980, 1, 5)); }, "before GPS time");
	rejects([] { TS::from_gps_week({0, 604800000000000LL}); }, "GPS offset");
	TS::Context exact;
	exact.tdb_minus_tt = 0.001;
	require(TS::convert({TT, D::MIN_DATETIME}, TDB, exact).stamp == D::MIN_DATETIME + 1000000,
	        "direct TT/TDB at minimum date");
	const auto last = TS::make(TAI, 2258, 11, 10, 23, 59, 59, 999999999);
	require(TS::elapsed({TAI, D::MIN_DATETIME}, last) == TS::Interval{11324534399LL, 999999999},
	        "wide elapsed");
	rejects([&] { TS::convert(last, TT); }, "overflow");
	for (const auto e : {TS::make(UTC, 2008, 12, 31, 23, 59, 60, 999999999),
	                     TS::make(UTC, 2008, 12, 31, 12, 0, 0, 1),
	                     TS::make(TT, 2000, 1, 1, 0, 0, 0, 1), TS::make(TAI, 1900, 1, 1), last}) {
		for (auto origin : {TS::Origin::JD, TS::Origin::MJD})
			require(TS::from_julian_date(TS::julian_date(e, origin)) == e, "split JD round trip");
		require(TS::parse(e.scale, TS::to_s(e)) == e, "text round trip");
	}
	rejects([] { TS::from_julian_date({UTC, TS::Origin::JD, 2451545, 1.0}); },
	        "invalid JD fraction");
	rejects([] { TS::parse(TT, "2000-01-01T00:00:00Z"); }, "Z with TT");
	rejects([] { TS::parse(UTC, "2000-01-01T00:00:00.0000000001Z"); }, "too many decimals");
	rejects([] { TS::convert({}, UTC); }, "missing scale");
	for (auto name : {"", "ET", "GMT", "GMST", "MET", "MRT"})
		rejects([&] { TS::scale_from_string(name); }, "unsupported scale");
	try {
		TS::scale_from_string("SCLK");
		throw std::runtime_error("uncorrelated SCLK accepted");
	} catch (const EFS::Error &e) {
		require(e.why().contains("SCLK") && e.why().contains("correlation"), "SCLK diagnostic");
	}
	require(TS::scale_from_string("TDT") == TT && TS::scale_from_string("GPST") == GPS, "aliases");
}

static void j2000() {
	const auto origin = TS::make(TT, 2000, 1, 1, 12);
	const auto civil = TS::parse(UTC, "2000-01-01T11:58:55.816Z");
	require(TS::seconds_since_j2000(origin) == 0 && TS::seconds_since_j2000(civil) == 0 &&
	            TS::from_seconds_since_j2000(0) == origin &&
	            TS::from_seconds_since_j2000(0, UTC) == civil,
	        "J2000 physical origin");
	require(TS::seconds_since_j2000(TS::make(TT, 2000, 1, 1)) == -43200 &&
	            TS::from_seconds_since_j2000(-43200.000000001L) ==
	                TS::parse(TT, "1999-12-31T23:59:59.999999999"),
	        "negative J2000 seconds");
	require(TS::from_seconds_since_j2000(43199.9999999999L) == TS::make(TT, 2000, 1, 2) &&
	            TS::from_seconds_since_j2000(-0.0000000006L).stamp == origin.stamp - 1,
	        "J2000 rounding");
	const auto leap = TS::parse(UTC, "2016-12-31T23:59:60.123456789Z");
	const auto next = TS::parse(UTC, "2017-01-01T00:00:00.123456789Z");
	const auto seconds = TS::seconds_since_j2000(leap);
	require(TS::seconds_since_j2000(next) - seconds == 1 &&
	            TS::from_seconds_since_j2000(seconds, UTC) == leap,
	        "J2000 includes leap seconds");
	TS::Context ctx;
	ctx.earth = TS::EarthOrientation{20000101, 0.35, TS::Quality::Observed, "test"};
	ctx.tdb_minus_tt = 0.0012;
	for (auto scale : {UTC, TAI, TT, UT1, TCG, TDB, TCB, GPS}) {
		const auto at_epoch = TS::convert(origin, scale, ctx);
		require(TS::seconds_since_j2000(at_epoch, ctx) == 0 &&
		            TS::from_seconds_since_j2000(0, scale, ctx) == at_epoch,
		        "J2000 clock conversions");
	}
	rejects([] { TS::from_seconds_since_j2000(INFINITY); }, "infinite J2000 seconds");
	rejects([] { TS::from_seconds_since_j2000(NAN); }, "NaN J2000 seconds");
	rejects([] { TS::from_seconds_since_j2000(1e20L); }, "J2000 overflow");
	rejects([] { TS::from_seconds_since_j2000(0, UT1); }, "J2000 missing DUT1");
	const auto low = TS::seconds_since_j2000({TT, D::MIN_DATETIME});
	const auto high = TS::seconds_since_j2000({TT, D::MAX_DATETIME});
	rejects([&] { TS::from_seconds_since_j2000(low - 1e-9L); }, "below minimum epoch");
	rejects([&] { TS::from_seconds_since_j2000(high + 1e-9L); }, "above maximum epoch");
}

static void ordinal_days() {
	require(D::fractional_day_of_year(D::make(2000, 2, 29, 12)) == 60.5L &&
	            D::from_fractional_day_of_year(2000, 60.5L) == D::make(2000, 2, 29, 12) &&
	            D::from_fractional_day_of_year(2100, 60.5L) == D::make(2100, 3, 1, 12),
	        "Gregorian ordinal");
	require(D::from_fractional_day_of_year(2023, 365.999999999999999L) == D::date(20240101),
	        "ordinal rounding across midnight");
	for (long double invalid :
	     {-1.L, 0.L, 0.999L, 366.L, 367.L, 1e30L, std::numeric_limits<long double>::infinity(),
	      std::numeric_limits<long double>::quiet_NaN()})
		rejects([&] { D::from_fractional_day_of_year(2023, invalid); }, "invalid ordinal");
	rejects([] { D::from_fractional_day_of_year(2258, 315); }, "partial last year");
	rejects([] { D::from_fractional_day_of_year(2258, 314.999999999999999L); }, "rounded past end");
	rejects([] { D::from_fractional_day_of_year(1899, 1); }, "year before EFS");
	rejects([] { D::from_fractional_day_of_year(2259, 1); }, "year after EFS");

	// Exercise both coordinate systems at each midnight, a fractional
	// instant and the final nanosecond, including both EFS endpoints.
	for (int day = 1; day <= D::MAX_DATE; ++day) {
		const auto start = day * D::DATE_PART;
		for (auto clock : {0ULL, 47123456789123ULL, D::MAX_NANOSECOND}) {
			const auto stamp = start + clock;
			const auto ordinal = D::fractional_day_of_year(stamp);
			require(D::from_fractional_day_of_year(D::year(stamp), ordinal) == stamp,
			        "fractional ordinal nanosecond round trip");
			const auto t = TS::seconds_since_j2000({TT, stamp});
			require(TS::from_seconds_since_j2000(t).stamp == stamp, "J2000 nanosecond round trip");
		}
	}
}

static void tle_epochs() {
	// First verification satellite from Vallado's SGP4-VER.TLE.
	constexpr auto line =
	    "1 00005U 58002B   00179.78495062  .00000023  00000-0  28098-4 0  4753\r\n";
	const auto vanguard = D::make_ns(2000, 6, 27, 18, 50, 19, 733568000);
	require(D::parse_tle_epoch(line) == vanguard &&
	            D::parse_tle_epoch("00179.78495062") == vanguard &&
	            D::format_tle_epoch(vanguard) == "00179.78495062",
	        "Vallado epoch");
	require(D::parse_tle_epoch("57001.00000000") == D::date(19570101) &&
	            D::parse_tle_epoch("56366.99999999") ==
	                D::make_ns(2056, 12, 31, 23, 59, 59, 999136000),
	        "TLE pivot");
	require(D::format_tle_epoch(D::make_ns(1999, 12, 31, 23, 59, 59, 999567999)) ==
	                "99365.99999999" &&
	            D::format_tle_epoch(D::make_ns(1999, 12, 31, 23, 59, 59, 999568000)) ==
	                "00001.00000000",
	        "TLE nearest tick and century carry");
	for (const auto text : {"", "1 00005U", "57001.0000000", "57001.000000000", "00A01.00000000",
	                        "0X001.00000000", "00001,00000000", "00001.0000000X", "00000.00000000",
	                        "01366.00000000", "00367.00000000", "00001.00000000 "})
		rejects([&] { D::parse_tle_epoch(text); }, "malformed TLE");
	rejects([] { D::format_tle_epoch(D::date(19561231)); }, "TLE too early");
	rejects([] { D::format_tle_epoch(D::date(20570101)); }, "TLE too late");
	rejects([] { D::format_tle_epoch(D::make_ns(2056, 12, 31, 23, 59, 59, 999568000)); },
	        "TLE rounding beyond pivot");
	for (auto d = D::date(19570101); d < D::date(20570101); d += D::DATE_PART) {
		const auto stamp = d + (d / D::DATE_PART * 1234567 % 100000000) * 864000;
		require(D::parse_tle_epoch(D::format_tle_epoch(stamp)) == stamp, "TLE century round trip");
	}
}

static void pairs() {
	constexpr std::array scales{TAI, UTC, TT, UT1, TCG, TDB, TCB, GPS};
	TS::Context context;
	context.earth = TS::EarthOrientation{20240229, -0.1, TS::Quality::Approximate, "synthetic"};
	const auto event = TS::make(UTC, 2024, 2, 29, 23, 59, 56, 123456789);
	for (auto a : scales) {
		require(TS::scale_from_string(TS::scale_name(a)) == a, "canonical scale");
		const auto base = TS::convert(event, a, context);
		for (auto b : scales) {
			const auto target = TS::convert(base, b, context);
			require(TS::convert(target, a, context) == base, "scale pair round trip");
		}
	}
}

int main() {
	try {
		published_examples();
		earth_rotation();
		history();
		representations();
		j2000();
		ordinal_days();
		tle_epochs();
		pairs();
		std::cout << "Time scales, 64 pairs, J2000, fractional ordinals and TLE epochs passed\n";
		return 0;
	} catch (const EFS::Error &e) {
		std::cerr << e.why() << '\n';
	} catch (const std::exception &e) {
		std::cerr << e.what() << '\n';
	}
	return 1;
}
