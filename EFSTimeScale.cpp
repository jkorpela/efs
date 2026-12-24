/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSTimeScale.cpp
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

/// @file EFSTimeScale.cpp
/// @brief Continuous clocks, UTC history and Earth rotation.

#include <EFSError.hpp>
#include <EFSTimeScale.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <iterator>

namespace EFS::DateTime::TimeScale {

using Tick = std::int64_t;
static constexpr Tick second = 1'000'000'000;
static constexpr Tick day = 86400 * second;
static constexpr Tick ttOffset = 32'184'000'000;
static constexpr Tick gpsOffset = 19 * second;
static constexpr int mjdBase = 15019; // EFS day 1 is MJD 15020.
static constexpr int gpsStart = 44244;

static int mjd(TimeStamp stamp) { return mjdBase + static_cast<int>(stamp / DATE_PART); }

static TimeStamp midnight(int date) {
	if (date <= mjdBase || date > mjdBase + MAX_DATE)
		throw Error("Day outside the EFS timestamp range");
	return static_cast<TimeStamp>(date - mjdBase) * DATE_PART;
}

static Tick clock_ns(Epoch e) {
	return static_cast<Tick>(e.stamp % DATE_PART) + (e.leap_second ? second : 0);
}

// Only round the correction, never a large absolute timestamp.
static Tick correction(double seconds) {
	if (!std::isfinite(seconds) || std::abs(seconds) >= 86400)
		throw Error("Clock correction must be finite and less than one day in magnitude");
	return std::llround(seconds * second);
}

static constexpr std::array<std::string_view, 9> names{"",    "UTC", "TAI", "TT", "UT1",
                                                       "TCG", "TDB", "TCB", "GPS"};

std::string_view scale_name(Scale scale) {
	const auto index = static_cast<unsigned>(scale);
	if (index == 0 || index >= names.size())
		throw Error("An explicit, supported time scale is required");
	return names[index];
}

Scale scale_from_string(std::string_view name) {
	if (name == "TDT")
		return Scale::TT;
	if (name == "GPST")
		return Scale::GPS;
	if (name == "SCLK")
		throw Error("SCLK requires a spacecraft identity and clock correlation data");
	if (name == "MET" || name == "MRT")
		throw Error("Mission clock requires a reference epoch and its time scale");
	if (name == "GMST")
		throw Error("GMST is a sidereal angle and requires a rotation model");
	for (unsigned i = 1; i < names.size(); ++i)
		if (names[i] == name)
			return static_cast<Scale>(i);
	throw Error("Missing, ambiguous or unsupported time scale '" + std::string(name) + "'");
}

// UTC before 1972. Each segment records the offset at its own start in
// nanoseconds and its drift in ns/s. Evaluated from the USNO TAI-UTC
// expressions, with the 1960 initial condition from the SOFA UTC history.
struct Drift {
	int start;
	Tick offset;
	int rate;
};
static constexpr Drift drifts[] = {
    {36934, 943482000, 15},  {37300, 1422818000, 15}, {37512, 1647570000, 15},
    {37665, 1845858000, 13}, {38334, 2697278800, 13}, {38395, 2765794000, 15},
    {38486, 2983730000, 15}, {38639, 3282018000, 15}, {38761, 3540130000, 15},
    {38820, 3716594000, 15}, {38942, 3974706000, 15}, {39004, 4155058000, 15},
    {39126, 4313170000, 30}, {39887, 6185682000, 30}};

// Effective MJDs of the 27 positive leaps following the 1972 baseline.
// USNO tai-utc.dat, checked against IERS Bulletin C 72.
static constexpr int leaps[] = {41499, 41683, 42048, 42413, 42778, 43144, 43509, 43874, 44239,
                                44786, 45151, 45516, 46247, 47161, 47892, 48257, 48804, 49169,
                                49534, 50083, 50630, 51179, 53736, 54832, 56109, 57204, 57754};

static Drift historical_segment(int date) {
	if (date < drifts[0].start)
		throw Error("UTC history begins on 1960-01-01");
	return *std::prev(std::upper_bound(std::begin(drifts), std::end(drifts), date,
	                                   [](int key, Drift d) { return key < d.start; }));
}

static Tick historical_offset(int date) {
	if (date >= 41317) {
		const auto count =
		    std::upper_bound(std::begin(leaps), std::end(leaps), date) - std::begin(leaps);
		return (10 + count) * second;
	}
	const auto segment = historical_segment(date);
	return segment.offset + Tick(date - segment.start) * 86400 * segment.rate;
}

struct UtcDay {
	TimeStamp start;
	Tick dat;    // TAI minus UTC at the start.
	Tick length; // Labeled nanoseconds including any step at the end.
	int rate;    // Historical drift in nanoseconds per UTC second.

	Tick offset(Tick clock) const { return dat + (clock * rate + second / 2) / second; }

	Tick from_atomic(Tick duration) const {
		return rate ? std::llround(static_cast<long double>(duration) * second / (second + rate))
		            : duration;
	}
};

static Tick extended_offset(int date, const LeapHistory &history) {
	int previous = 20270101;
	int offset = 37;
	int result = offset;
	for (const auto &row : history.additions) {
		if (row.yyyymmdd <= previous || row.yyyymmdd % 100 != 1 ||
		    row.yyyymmdd > history.valid_through ||
		    std::abs(Tick(row.tai_minus_utc) - offset) != 1 || row.tai_minus_utc < 0)
			throw Error("Invalid UTC extension. Supply ordered month starts and one-second steps");
		const int effective = mjd(DateTime::date(row.yyyymmdd));
		previous = row.yyyymmdd;
		offset = row.tai_minus_utc;
		if (effective <= date)
			result = offset;
	}
	return Tick(result) * second;
}

static UtcDay utc_day(int date, const LeapHistory &history) {
	// A caller extending the horizon explicitly attests to the intervening history.
	const int last = mjd(DateTime::date(history.valid_through));
	if (date > last)
		throw Error("UTC date exceeds the supplied leap-second history");
	if (history.version.empty() ||
	    ((history.valid_through > 20270101 || !history.additions.empty()) &&
	     history.version == LeapHistory{}.version))
		throw Error("Supply a version for the updated UTC history");
	const auto offset = [&](int at) {
		if (at > 57754 && !history.additions.empty())
			return extended_offset(at, history);
		return historical_offset(at);
	};
	const Tick begin = offset(date);
	// A pre-1972 clock ran at a slightly different rate even on days with
	// fractional steps. Invert that rate over the exact atomic interval.
	UtcDay result{midnight(date), begin, day, date < 41317 ? historical_segment(date).rate : 0};
	result.length = result.from_atomic(day + offset(date + 1) - begin);
	return result;
}

static Epoch utc_label(const UtcDay &u, Tick time) {
	if (time < 0 || time >= u.length)
		throw Error("UTC time outside this day or inconsistent DUT1 date");
	const bool leap = time >= day;
	return {Scale::UTC, u.start + (leap ? time - second : time), leap};
}

static UtcDay checked_utc(Epoch e, const Context &context) {
	if (e.scale != Scale::UTC)
		throw Error("A UTC reading is required");
	Gregorian::require_valid(e.stamp);
	const auto u = utc_day(mjd(e.stamp), context.history);
	if ((e.leap_second && clock_ns(e) < day) || clock_ns(e) >= u.length)
		throw Error("Invalid UTC leap-second label");
	return u;
}

static void validate(Epoch e, const Context &context) {
	scale_name(e.scale);
	if (e.scale == Scale::UTC) {
		checked_utc(e, context);
		return;
	}
	Gregorian::require_valid(e.stamp);
	if (e.leap_second)
		throw Error("Only UTC has leap-second labels");
	if (e.scale == Scale::GPS && mjd(e.stamp) < gpsStart)
		throw Error("GPS time starts at 1980-01-06 00:00:00 GPS");
}

static TimeStamp utc_to_tai(Epoch e, const UtcDay &u) {
	const auto clock = clock_ns(e);
	return add_nanoseconds(u.start, clock + u.offset(clock));
}

static Epoch utc_from_tai(TimeStamp tai, const Context &context) {
	int date = mjd(tai);
	const int last = mjd(DateTime::date(context.history.valid_through));
	if (date > last + 1)
		throw Error("TAI instant exceeds the supplied UTC history");
	if (date == last + 1)
		--date;
	auto u = utc_day(date, context.history);
	if (tai < u.start + u.dat)
		u = utc_day(date - 1, context.history);
	const Tick since =
	    days_between(u.start, tai) * day + static_cast<Tick>(tai % DATE_PART) - u.dat;
	return utc_label(u, u.from_atomic(since));
}

double tai_minus_utc(Epoch utc, const Context &context) {
	return checked_utc(utc, context).offset(clock_ns(utc)) / 1e9;
}

// Map a labeled UTC clock to a continuous UT1 reading with the UTC date
// as origin. At a leap the DUT1 samples and TAI-UTC jump by the same step.
struct Rotation {
	UtcDay utc;
	Tick initial;
	Tick slope;

	Tick dut1(Tick t) const {
		return initial +
		       (slope ? std::llround(static_cast<long double>(t) * slope / utc.length) : 0);
	}
};

static Rotation rotation(const Context &context) {
	if (!context.earth)
		throw Error("UT1 requires UT1-UTC (DUT1) for the UTC date");
	const auto &data = *context.earth;
	if (data.version.empty() ||
	    (data.quality != Quality::Observed && data.quality != Quality::Predicted &&
	     data.quality != Quality::Approximate))
		throw Error("DUT1 requires a version and observation quality");
	const auto u = utc_day(mjd(DateTime::date(data.utc_date)), context.history);
	const auto initial = correction(data.dut1);
	const Tick slope =
	    data.next_dut1 ? correction(*data.next_dut1) - initial - (u.length - day) : 0;
	if (slope <= -u.length)
		throw Error("Non-increasing UT1 samples");
	return {u, initial, slope};
}

static Tick dut1(Epoch utc, const Rotation &r) {
	if (start_of_day(utc.stamp) != r.utc.start)
		throw Error("DUT1 is for a different UTC date");
	return r.dut1(clock_ns(utc));
}

double ut1_minus_utc(Epoch utc, const Context &context) {
	checked_utc(utc, context);
	return dut1(utc, rotation(context)) / 1e9;
}

double tt_minus_ut1(Epoch utc, const Context &context) {
	const auto u = checked_utc(utc, context);
	return (ttOffset + u.offset(clock_ns(utc)) - dut1(utc, rotation(context))) / 1e9;
}

static TimeStamp ut1_to_tai(TimeStamp ut1, const Context &context) {
	const auto r = rotation(context);
	const auto difference = days_between(r.utc.start, ut1);
	if (difference < -1 || difference > 2)
		throw Error("DUT1 is for a different UTC date");
	const Tick relative = difference * day + static_cast<Tick>(ut1 % DATE_PART) - r.initial;
	if (relative < 0 || relative >= r.utc.length + r.slope)
		throw Error("UT1 reading is outside the supplied UTC date");
	const Tick t = r.slope ? std::llround(static_cast<long double>(relative) * r.utc.length /
	                                      (r.utc.length + r.slope))
	                       : relative;
	return utc_to_tai(utc_label(r.utc, t), r.utc);
}

// IAU 2000 B1.9 and 2006 B3. Apply the small rate difference to the
// separation from JD 2443144.5003725, retaining the fraction of the day.
static constexpr long double lg = 6.969290134e-10L;
static constexpr long double lb = 1.550519768e-8L;
static constexpr Tick tdb0 = -65500;

static Tick coordinate_shift(TimeStamp t, long double rate, Tick origin, bool inverse) {
	const long double dt = (mjd(t) - 43144) * static_cast<long double>(day) +
	                       static_cast<Tick>(t % DATE_PART) - ttOffset;
	// Scaled = coordinate - rate * dt + origin. Solve for the coordinate
	// before rounding the inverse correction.
	const auto delta = origin - rate * dt;
	return std::llround(inverse ? -delta / (1 - rate) : delta);
}

// The four largest coefficients need more than 32 bits. Both groups are
// integral femtoseconds and are exactly representable as doubles.
struct TdbBlock {
	double low[4];
	std::int32_t high[22];
};

#include <EFSTdb.inc>

static_assert(std::size(tdb_blocks) * tdb_days >= DateTime::MAX_DATE);

double tdb_minus_tt(Epoch tt) {
	if (tt.scale != Scale::TT || tt.leap_second)
		throw Error("Geocentric TDB requires a TT epoch");
	DateTime::Gregorian::require_valid(tt.stamp);
	const auto day = tt.stamp / DateTime::DATE_PART - 1;
	const auto &block = tdb_blocks[day / tdb_days];
	const double fraction =
	    static_cast<double>(tt.stamp % DateTime::DATE_PART) / (DateTime::MAX_NANOSECOND + 1);
	const double x = (day % tdb_days + fraction) * (2.0 / tdb_days) - 1;
	// Clenshaw recurrence on the local interval [-1, 1].
	double a = 0, b = 0;
	auto step = [&](double coefficient) {
		const double next = 2 * x * a - b + coefficient;
		b = a;
		a = next;
	};
	for (auto i = std::size(block.high); i != 0; --i)
		step(block.high[i - 1]);
	for (auto i = std::size(block.low); i > 1; --i)
		step(block.low[i - 1]);
	return (x * a - b + block.low[0]) * 1e-15;
}

static Tick barycentric_correction(TimeStamp tt, const Context &context) {
	if (context.tdb_minus_tt)
		return correction(*context.tdb_minus_tt);
	return correction(tdb_minus_tt({Scale::TT, tt}));
}

static TimeStamp tt_from_tdb(TimeStamp tdb, const Context &context) {
	const auto first = barycentric_correction(tdb, context);
	const auto estimate = add_nanoseconds(tdb, -first);
	if (context.tdb_minus_tt)
		return estimate;
	return add_nanoseconds(tdb, -barycentric_correction(estimate, context));
}

static bool dynamical(Scale scale) {
	return scale == Scale::TT || scale == Scale::TCG || scale == Scale::TDB || scale == Scale::TCB;
}

// TT is the natural intermediate for coordinate scales. Staying on this
// path also avoids a spurious TAI underflow near the first supported date.
static TimeStamp to_tt(Epoch input, const Context &context) {
	const auto t = input.stamp;
	switch (input.scale) {
	case Scale::TT:
		return t;
	case Scale::TCG:
		return add_nanoseconds(t, coordinate_shift(t, lg, 0, false));
	case Scale::TDB:
		return tt_from_tdb(t, context);
	case Scale::TCB:
		return tt_from_tdb(add_nanoseconds(t, coordinate_shift(t, lb, tdb0, false)), context);
	default:
		throw Error("Invalid dynamical scale");
	}
}

static Epoch from_tt(TimeStamp tt, Scale target, const Context &context) {
	if (target == Scale::TT)
		return {target, tt};
	if (target == Scale::TCG)
		return {target, add_nanoseconds(tt, coordinate_shift(tt, lg, 0, true))};
	const auto tdb = add_nanoseconds(tt, barycentric_correction(tt, context));
	if (target == Scale::TDB)
		return {target, tdb};
	return {target, add_nanoseconds(tdb, coordinate_shift(tdb, lb, tdb0, true))};
}

static TimeStamp to_tai(Epoch input, const Context &context) {
	switch (input.scale) {
	case Scale::TAI:
		return input.stamp;
	case Scale::GPS:
		return add_nanoseconds(input.stamp, gpsOffset);
	case Scale::UT1:
		return ut1_to_tai(input.stamp, context);
	default:
		return add_nanoseconds(to_tt(input, context), -ttOffset);
	}
}

static Epoch from_tai(TimeStamp tai, Scale target, const Context &context) {
	switch (target) {
	case Scale::UTC:
		return utc_from_tai(tai, context);
	case Scale::TAI:
		return {target, tai};
	case Scale::GPS: {
		const auto gps = add_nanoseconds(tai, -gpsOffset);
		if (mjd(gps) < gpsStart)
			throw Error("Instant precedes GPS epoch");
		return {target, gps};
	}
	case Scale::UT1: {
		const auto utc = utc_from_tai(tai, context);
		const auto r = rotation(context);
		return {target, add_nanoseconds(r.utc.start, clock_ns(utc) + dut1(utc, r))};
	}
	default:
		if (!dynamical(target))
			throw Error("Invalid output time scale");
		return from_tt(add_nanoseconds(tai, ttOffset), target, context);
	}
}

Epoch convert(Epoch input, Scale target, const Context &context) {
	if (input.scale == Scale::UTC) {
		const auto u = checked_utc(input, context);
		if (target == Scale::UTC)
			return input;
		if (target == Scale::UT1)
			return {target,
			        add_nanoseconds(u.start, clock_ns(input) + dut1(input, rotation(context)))};
		return from_tai(utc_to_tai(input, u), target, context);
	}
	validate(input, context);
	if (input.scale == target)
		return input;
	// These direct pairs require neither a UTC table nor an ephemeris.
	const auto t = input.stamp;
	if (input.scale == Scale::TCB && target == Scale::TDB)
		return {target, add_nanoseconds(t, coordinate_shift(t, lb, tdb0, false))};
	if (input.scale == Scale::TDB && target == Scale::TCB)
		return {target, add_nanoseconds(t, coordinate_shift(t, lb, tdb0, true))};
	if (dynamical(input.scale) && dynamical(target))
		return from_tt(to_tt(input, context), target, context);
	return from_tai(to_tai(input, context), target, context);
}

Interval elapsed(Epoch start, Epoch end, const Context &context) {
	return elapsed(start, end, context, context);
}

Interval elapsed(Epoch start, Epoch end, const Context &start_context, const Context &end_context) {
	const auto a = convert(start, Scale::TAI, start_context).stamp;
	const auto b = convert(end, Scale::TAI, end_context).stamp;
	const Tick delta = static_cast<Tick>(b % DATE_PART) - static_cast<Tick>(a % DATE_PART);
	const Tick remainder = (delta % second + second) % second;
	return {days_between(a, b) * 86400 + (delta - remainder) / second, static_cast<int>(remainder)};
}

double seconds_of_day(Epoch reading, const Context &context) {
	validate(reading, context);
	return clock_ns(reading) / 1e9;
}

Epoch make(Scale scale, int y, int m, int d, int h, int min, int sec, int ns,
           const Context &context) {
	const bool leap = sec == 60;
	const Epoch result{scale, DateTime::make_ns(y, m, d, h, min, leap ? 59 : sec, ns), leap};
	validate(result, context);
	return result;
}

Epoch parse(Scale scale, std::string_view text, const Context &context) {
	if (text.ends_with('Z')) {
		if (scale != Scale::UTC)
			throw Error("Z requires UTC");
		text.remove_suffix(1);
	}
	const auto digits = [](std::string_view field) {
		int value = 0;
		for (char c : field) {
			if (c < '0' || c > '9')
				throw Error("Invalid calendar digit");
			value = value * 10 + (c - '0');
		}
		return value;
	};
	const bool iso = text.size() >= 10 && text[4] == '-' && text[7] == '-';
	const unsigned width = iso ? 10 : 8;
	if (text.size() < width)
		throw Error("Expected YYYYMMDD or YYYY-MM-DD");
	const int year = digits(text.substr(0, 4));
	const int month = digits(text.substr(iso ? 5 : 4, 2));
	const int date = digits(text.substr(width - 2, 2));
	text.remove_prefix(width);
	if (text.empty())
		return make(scale, year, month, date, 0, 0, 0, 0, context);
	if (text.size() < 9 || text[0] != 'T' || text[3] != ':' || text[6] != ':')
		throw Error("Expected Thh:mm:ss");
	int fraction = 0;
	if (text.size() > 9) {
		if (text[9] != '.' || text.size() < 11 || text.size() > 19)
			throw Error("Expected one to nine fractional digits");
		fraction = digits(text.substr(10));
		for (auto i = text.size(); i < 19; ++i)
			fraction *= 10;
	}
	return make(scale, year, month, date, digits(text.substr(1, 2)), digits(text.substr(4, 2)),
	            digits(text.substr(7, 2)), fraction, context);
}

std::string to_s(Epoch e, const Context &context) {
	validate(e, context);
	int y, m, d, h, min, sec, ns;
	DateTime::get_ns(e.stamp, y, m, d, h, min, sec, ns);
	char buffer[32];
	std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02dT%02d:%02d:%02d.%09d%s", y, m, d, h, min,
	              e.leap_second ? 60 : sec, ns, e.scale == Scale::UTC ? "Z" : "");
	return buffer;
}

double utc_day_length(Epoch utc, const Context &context) {
	return static_cast<double>(checked_utc(utc, context).length) / second;
}

static Tick day_length(Scale scale, int date, const Context &context) {
	return scale == Scale::UTC ? utc_day(date, context.history).length : day;
}

JulianDate julian_date(Epoch e, Origin origin, const Context &context) {
	int date = mjd(e.stamp);
	Tick length = day;
	if (e.scale == Scale::UTC)
		length = checked_utc(e, context).length;
	else
		validate(e, context);
	double fraction = static_cast<double>(clock_ns(e)) / length;
	if (origin == Origin::JD) {
		date += 2400000;
		if (fraction >= 0.5) {
			++date;
			fraction -= 0.5;
		} else
			fraction += 0.5;
	} else if (origin != Origin::MJD)
		throw Error("Invalid Julian date origin");
	return {e.scale, origin, date, fraction};
}

Epoch from_julian_date(JulianDate jd, const Context &context) {
	if (!(jd.fraction >= 0 && jd.fraction < 1))
		throw Error("Julian date fraction must be in [0,1)");
	Tick date = jd.day;
	long double fraction = jd.fraction;
	if (jd.origin == Origin::JD) {
		date -= 2400000;
		fraction -= 0.5L;
		if (fraction < 0) {
			--date;
			fraction += 1;
		}
	} else if (jd.origin != Origin::MJD)
		throw Error("Invalid Julian date origin");
	if (date <= mjdBase || date > mjdBase + MAX_DATE)
		throw Error("Julian date outside EFS range");
	auto length = day_length(jd.scale, static_cast<int>(date), context);
	Tick time = std::llround(fraction * length);
	if (time == length) {
		++date;
		time = 0;
	}
	const auto start = midnight(static_cast<int>(date));
	if (jd.scale == Scale::UTC)
		return utc_label(utc_day(static_cast<int>(date), context.history), time);
	const Epoch e{jd.scale, start + time};
	validate(e, context);
	return e;
}

double julian_centuries(Epoch e, const Context &context) {
	const auto jd = julian_date(e, Origin::JD, context);
	return (jd.day - 2451545 + jd.fraction) / 36525.0;
}

static constexpr int j2000Mjd = 51544; // Noon TT, 2000-01-01.

long double seconds_since_j2000(Epoch reading, const Context &context) {
	const auto tt = convert(reading, Scale::TT, context);
	const Tick days = mjd(tt.stamp) - j2000Mjd;
	return days * 86400 + (clock_ns(tt) - day / 2) / 1e9L;
}

Epoch from_seconds_since_j2000(long double seconds, Scale target, const Context &context) {
	// Bound the integer conversion even for NaN and huge inputs. The exact
	// supported day range is checked after rounding at a midnight boundary.
	if (!(std::abs(seconds) < MAX_DATE * 86400LL))
		throw Error("Seconds since J2000 outside the EFS timestamp range");
	const auto whole = static_cast<Tick>(seconds);
	int date = j2000Mjd + static_cast<int>(whole / 86400);
	Tick ns = day / 2 + (whole % 86400) * second + std::llround((seconds - whole) * second);
	if (ns < 0) {
		--date;
		ns += day;
	} else if (ns >= day) {
		++date;
		ns -= day;
	}
	return convert({Scale::TT, midnight(date) + ns}, target, context);
}

GpsWeek gps_week(Epoch reading, const Context &context) {
	const auto gps = convert(reading, Scale::GPS, context);
	const int days = mjd(gps.stamp) - gpsStart;
	return {days / 7, (days % 7) * day + clock_ns(gps)};
}

Epoch from_gps_week(GpsWeek value) {
	if (value.week < 0 || value.week > (MAX_DATE + mjdBase - gpsStart) / 7 ||
	    value.nanoseconds_of_week < 0 || value.nanoseconds_of_week >= 7 * day)
		throw Error("GPS week or time of week outside range");
	const auto date = gpsStart + 7 * value.week + static_cast<int>(value.nanoseconds_of_week / day);
	return {Scale::GPS, midnight(date) + value.nanoseconds_of_week % day};
}

} // namespace EFS::DateTime::TimeScale
