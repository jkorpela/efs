/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSTimeScaleOperations.hpp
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

/// @file EFSTimeScaleOperations.hpp
/// @brief Typed time_scale conversions shared by Ruby, Python and Elixir.
#pragma once
#include <EFSError.hpp>
#include <EFSTimeScale.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace EFS::Binding {
namespace TS = DateTime::TimeScale;

// Host values are borrowed on input. Python owns each temporary output.
template <class Host> struct TimeOperations {
	using V = typename Host::Input;
	using R = typename Host::Output;
	Host h;
	int count;

	V arg(int i) const { return h.arg(i); }
	int integer(V v) const {
		const auto n = h.integer(v);
		if (n < std::numeric_limits<int>::min() || n > std::numeric_limits<int>::max())
			throw Error("Expected a 32-bit integer");
		return static_cast<int>(n);
	}
	int number(int i, int fallback = 0) const { return i < count ? integer(arg(i)) : fallback; }
	double real(V v) const {
		const double x = h.real(v);
		if (!std::isfinite(x))
			throw Error("Expected a finite number");
		return x;
	}
	double num(int i) const { return real(arg(i)); }
	V field(V v, const char *key) const { return h.get(v, key); }
	bool present(V v, const char *key) const { return !h.nil(field(v, key)); }
	double get(V v, const char *key, double fallback = 0) const {
		const auto x = field(v, key);
		return h.nil(x) ? fallback : real(x);
	}
	std::optional<double> optional(V v, const char *key) const {
		const auto x = field(v, key);
		if (h.nil(x))
			return {};
		return real(x);
	}
	void length(V v, std::size_t n) const {
		if (h.size(v) != n)
			throw Error("Invalid time array length");
	}
	R pair(auto first, auto second) const {
		return h.list(2, [&](auto i) { return i == 0 ? h.make(first) : h.make(second); });
	}
	TS::Scale scale(V v) const { return TS::scale_from_string(h.text(v)); }
	TS::Epoch epoch(V v) const {
		return {scale(field(v, "scale")), h.stamp(field(v, "stamp")),
		        present(v, "leap_second") && h.boolean(field(v, "leap_second"))};
	}
	R out(TS::Epoch e) const {
		return h.map({{"scale", h.make(TS::scale_name(e.scale))},
		              {"stamp", h.make(e.stamp)},
		              {"leap_second", h.make(e.leap_second)}});
	}
	static std::string_view quality(TS::Quality v) {
		switch (v) {
		case TS::Quality::Observed:
			return "observed";
		case TS::Quality::Predicted:
			return "predicted";
		case TS::Quality::Approximate:
			return "approximate";
		}
		throw Error("Invalid observation quality");
	}
	TS::Quality read_quality(V v) const {
		auto s = h.text(v);
		for (auto q : {TS::Quality::Observed, TS::Quality::Predicted, TS::Quality::Approximate})
			if (quality(q) == s)
				return q;
		throw Error("Expected observed, predicted or approximate");
	}
	// Context contains string_views and a span. Own their backing storage for
	// the complete invocation, including both contexts in elapsed().
	struct Context {
		TS::Context data;
		std::string history, version;
		std::vector<TS::LeapSecond> steps;
		operator const TS::Context &() const { return data; }
		Context(const Context &) = delete;
		Context(const TimeOperations &api, int i) {
			const auto &h = api.h;
			if (i >= api.count || h.nil(api.arg(i)))
				return;
			const auto v = api.arg(i);
			data.tdb_minus_tt = api.optional(v, "tdb_minus_tt");
			if (api.present(v, "history")) {
				const auto hist = h.get(v, "history");
				history = h.text(h.get(hist, "version"));
				if (api.present(hist, "additions"))
					h.each(h.get(hist, "additions"), [&](V entry) {
						api.length(entry, 2);
						steps.push_back(
						    {api.integer(h.item(entry, 0)), api.integer(h.item(entry, 1))});
					});
				data.history = {history, api.integer(h.get(hist, "valid_through")), steps};
			}
			if (api.present(v, "dut1") || api.present(v, "utc_date") ||
			    api.present(v, "next_dut1")) {
				version = api.present(v, "version") ? h.text(h.get(v, "version")) : "caller";
				data.earth = TS::EarthOrientation{
				    api.integer(h.get(v, "utc_date")), api.real(h.get(v, "dut1")),
				    api.present(v, "quality") ? api.read_quality(h.get(v, "quality"))
					                          : TS::Quality::Approximate,
				    version, api.optional(v, "next_dut1")};
			}
		}
	};
	Context ctx(int i) const { return Context(*this, i); }
	R datetime_fractional_day_of_year() const {
		auto t = h.stamp(arg(0));
		DateTime::Gregorian::require_valid(t);
		if (count == 2 && h.boolean(arg(1)))
			return pair(DateTime::day_of_year(t), t % DateTime::DATE_PART);
		return h.make(static_cast<double>(DateTime::fractional_day_of_year(t)));
	}
	R datetime_from_fractional_day_of_year() const {
		long double day;
		if (h.is_list(arg(1))) {
			length(arg(1), 2);
			auto n = h.stamp(h.item(arg(1), 1));
			if (n > DateTime::MAX_NANOSECOND)
				throw Error("Invalid ordinal nanoseconds");
			day = integer(h.item(arg(1), 0)) + n / 86400e9L;
		} else
			day = num(1);
		return h.make(DateTime::from_fractional_day_of_year(number(0), day));
	}
	R datetime_parse_tle_epoch() const { return h.make(DateTime::parse_tle_epoch(h.text(arg(0)))); }
	R datetime_format_tle_epoch() const {
		return h.make(DateTime::format_tle_epoch(h.stamp(arg(0))));
	}
	R timescale_scale_from_string() const { return h.make(TS::scale_name(scale(arg(0)))); }
	R timescale_scale_name() const { return h.make(TS::scale_name(scale(arg(0)))); }
	R timescale_make() const {
		return out(TS::make(scale(arg(0)), number(1), number(2), number(3), number(4), number(5),
		                    number(6), number(7), ctx(8)));
	}
	R timescale_parse() const { return out(TS::parse(scale(arg(0)), h.text(arg(1)), ctx(2))); }
	R timescale_to_s() const { return h.make(TS::to_s(epoch(arg(0)), ctx(1))); }
	R timescale_convert() const { return out(TS::convert(epoch(arg(0)), scale(arg(1)), ctx(2))); }
	R timescale_elapsed() const {
		auto a = epoch(arg(0)), b = epoch(arg(1));
		const auto v = count == 4 ? TS::elapsed(a, b, ctx(2), ctx(3)) : TS::elapsed(a, b, ctx(2));
		return pair(v.seconds, v.nanoseconds);
	}
	R timescale_tai_minus_utc() const { return h.make(TS::tai_minus_utc(epoch(arg(0)), ctx(1))); }
	R timescale_ut1_minus_utc() const { return h.make(TS::ut1_minus_utc(epoch(arg(0)), ctx(1))); }
	R timescale_tt_minus_ut1() const { return h.make(TS::tt_minus_ut1(epoch(arg(0)), ctx(1))); }
	R timescale_seconds_of_day() const { return h.make(TS::seconds_of_day(epoch(arg(0)), ctx(1))); }
	R timescale_utc_day_length() const { return h.make(TS::utc_day_length(epoch(arg(0)), ctx(1))); }
	static TS::Origin origin(std::string_view s) {
		if (s == "JD")
			return TS::Origin::JD;
		if (s == "MJD")
			return TS::Origin::MJD;
		throw Error("Expected JD or MJD");
	}
	R timescale_julian_date() const {
		auto d = TS::julian_date(epoch(arg(0)), count > 1 ? origin(h.text(arg(1))) : TS::Origin::JD,
		                         ctx(2));
		return h.map(
		    {{"scale", h.make(TS::scale_name(d.scale))},
			 {"origin", h.make(std::string_view(d.origin == TS::Origin::JD ? "JD" : "MJD"))},
			 {"day", h.make(d.day)},
			 {"fraction", h.make(d.fraction)}});
	}
	R timescale_from_julian_date() const {
		auto v = arg(0);
		return out(
		    TS::from_julian_date({scale(field(v, "scale")), origin(h.text(field(v, "origin"))),
			                      integer(field(v, "day")), real(field(v, "fraction"))},
			                     ctx(1)));
	}
	R timescale_julian_centuries() const {
		return h.make(TS::julian_centuries(epoch(arg(0)), ctx(1)));
	}
	R timescale_seconds_since_j2000() const {
		auto sec = TS::seconds_since_j2000(epoch(arg(0)), ctx(1));
		if (count == 3 && h.boolean(arg(2))) {
			auto whole = static_cast<std::int64_t>(std::floor(sec));
			return pair(whole, std::llround((sec - whole) * 1e9L));
		}
		return h.make(static_cast<double>(sec));
	}
	R timescale_from_seconds_since_j2000() const {
		long double seconds;
		if (h.is_list(arg(0))) {
			length(arg(0), 2);
			auto ns = integer(h.item(arg(0), 1));
			if (ns < 0 || ns >= 1000000000)
				throw Error("Invalid fractional nanoseconds");
			seconds = h.integer(h.item(arg(0), 0)) + ns / 1e9L;
		} else
			seconds = num(0);
		return out(TS::from_seconds_since_j2000(seconds, count > 1 ? scale(arg(1)) : TS::Scale::TT,
		                                        ctx(2)));
	}
	R timescale_gps_week() const {
		auto w = TS::gps_week(epoch(arg(0)), ctx(1));
		return pair(w.week, w.nanoseconds_of_week);
	}
	R timescale_from_gps_week() const {
		length(arg(0), 2);
		return out(TS::from_gps_week({integer(h.item(arg(0), 0)), h.integer(h.item(arg(0), 1))}));
	}
	R timescale_tdb_minus_tt() const { return h.make(TS::tdb_minus_tt(epoch(arg(0)))); }
};
} // namespace EFS::Binding
