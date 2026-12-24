/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSTimeScaleReference.cpp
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

/// @file EFSTimeScaleReference.cpp
/// @brief Optional comparison against a separately installed ERFA shared library.

#include <EFSError.hpp>
#include <EFSTimeScale.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

// Public C entry points. Only this test executable links to ERFA.
extern "C" {
int eraDat(int, int, int, double, double *);
int eraDtf2d(const char *, int, int, int, int, int, double, double *, double *);
int eraUtctai(double, double, double *, double *);
int eraUtcut1(double, double, double, double *, double *);
int eraTaitt(double, double, double *, double *);
int eraTttcg(double, double, double *, double *);
int eraTttdb(double, double, double, double *, double *);
int eraTdbtcb(double, double, double *, double *);
double eraDtdb(double, double, double, double, double, double);
}

namespace TS = EFS::DateTime::TimeScale;
namespace D = EFS::DateTime;
using enum TS::Scale;

struct Split {
	double a, b;
};

static void status(int code) {
	// The distributed ERFA leap table can warn about recent years.
	if (code != 0 && code != 1)
		throw std::runtime_error("ERFA rejected test input");
}

// Subtract the integer day before adding the small clock fraction.
static double difference(TS::Epoch e, Split reference) {
	const auto value = TS::julian_date(e);
	return std::abs((value.day - reference.a) + (value.fraction - reference.b)) * 86400e9;
}

// Evaluate between interpolation nodes throughout the civil range. Also
// check both sides of every block boundary at nanosecond separation.
static void geocentric_model() {
	double peak = 0;
	int count = 0;
	const auto compare = [&](EFS::TimeStamp stamp) {
		const TS::Epoch tt{TT, stamp};
		const auto jd = TS::julian_date(tt);
		const double expected = eraDtdb(jd.day, jd.fraction, 0, 0, 0, 0);
		const double error = std::abs(TS::tdb_minus_tt(tt) - expected);
		if (!(error < 1e-13))
			throw std::runtime_error("TDB model error on " + TS::to_s(tt) +
			                         " in fs: " + std::to_string(error * 1e15));
		peak = std::max(peak, error);
		++count;
	};
	for (int i = 0; i < D::MAX_DATE; ++i) {
		const auto stamp = (i + 1) * D::DATE_PART;
		compare(stamp + (i * 7919ULL % 86400) * 1000000000ULL + 123456789);
		if (i % 32 == 0) {
			if (i)
				compare(stamp - D::DATE_PART + D::MAX_NANOSECOND);
			compare(stamp);
		}
	}
	compare(D::MAX_DATETIME);
	std::cout << count << " geocentric TDB samples. Maximum model difference " << peak * 1e12
	          << " ps.\n";
}

int main() {
	try {
		geocentric_model();
		int dates = 0, leaps = 0;
		double worst = 0, approximation = 0;
		const auto first = D::date(19600101);
		const auto end = D::date(20270101);
		for (auto date = first; date < end; date += D::DATE_PART) {
			int y, m, d;
			D::get_ymd(date, y, m, d);
			const auto civil = D::to_yyyymmdd(date);
			double dat;
			status(eraDat(y, m, d, 0, &dat));
			if (std::abs(TS::tai_minus_utc({UTC, date}) - dat) > 1e-12)
				throw std::runtime_error("UTC history mismatch on " + std::to_string(civil));
			const bool leap = y >= 1972 && TS::tai_minus_utc({UTC, date + D::DATE_PART}) > dat;
			++dates;
			for (int extra = 0; extra <= int(leap); ++extra) {
				leaps += extra;
				int h = extra ? 23 : 10, min = extra ? 59 : 23, sec = extra ? 60 : 17;
				const auto utc = TS::make(UTC, y, m, d, h, min, sec, 123456789);
				Split u, atomic, terrestrial, geo, rotation, solar, bary;
				status(eraDtf2d("UTC", y, m, d, h, min, sec + .123456789, &u.a, &u.b));
				status(eraUtctai(u.a, u.b, &atomic.a, &atomic.b));
				status(eraTaitt(atomic.a, atomic.b, &terrestrial.a, &terrestrial.b));
				status(eraTttcg(terrestrial.a, terrestrial.b, &geo.a, &geo.b));
				TS::Context context;
				const double delta = eraDtdb(terrestrial.a, terrestrial.b, 0, 0, 0, 0);
				context.tdb_minus_tt = delta;
				status(eraTttdb(terrestrial.a, terrestrial.b, delta, &solar.a, &solar.b));
				status(eraTdbtcb(solar.a, solar.b, &bary.a, &bary.b));
				auto compare = [&](TS::Scale target, Split reference) {
					const auto actual = TS::convert(utc, target, context);
					const auto error = difference(actual, reference);
					worst = std::max(worst, error);
					// A historical UTC reading can require one rounding for drift,
					// one for TDB-TT and one for the TCB rate. The pre-1972 UTC
					// quasi-day length also resolves the rate at fractional steps.
					const double bound = y < 1972 ? 1.6 : 1.1;
					if (error > bound)
						throw std::runtime_error(std::to_string(civil) + " " +
						                         std::string(TS::scale_name(target)) +
						                         " differs by " + std::to_string(error) + " ns");
				};
				compare(UTC, u);
				compare(TAI, atomic);
				compare(TT, terrestrial);
				compare(TCG, geo);
				compare(TDB, solar);
				compare(TCB, bary);
				if (y >= 1972) {
					context.earth =
					    TS::EarthOrientation{civil, -0.211, TS::Quality::Approximate, "test"};
					status(eraUtcut1(u.a, u.b, -0.211, &rotation.a, &rotation.b));
					compare(UT1, rotation);
				}
				approximation = std::max(approximation, difference(TS::convert(utc, TDB), solar));
				if (TS::convert(TS::convert(utc, TAI), UTC) != utc)
					throw std::runtime_error("UTC round trip failed on " + std::to_string(civil));
			}
		}
		std::cout << dates << " dates and " << leaps
		          << " leap labels. Maximum error with ERFA TDB correction " << worst
		          << " ns. Maximum default UTC to TDB error " << approximation << " ns.\n";
		if (leaps != 27 || approximation > 1.1)
			return 1;
		return 0;
	} catch (const EFS::Error &e) {
		std::cerr << e.why() << '\n';
	} catch (const std::exception &e) {
		std::cerr << e.what() << '\n';
	}
	return 1;
}
