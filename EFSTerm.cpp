/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSTerm.cpp
* Date    : 10/10/2018 (2/13/1999)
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

/// @file EFSTerm.cpp
/// @brief Parsing, formatting and arithmetic for EFS::Term.

#include <EFSTerm.hpp>

#include "EFSDateParsing.hpp"
#include <EFSDateTimeCalc.hpp>

#include <array>
#include <istream>
#include <limits>
#include <ostream>
#include <string_view>

namespace EFS {

// Keep the private tables and checks out of the shared library's exports.

/// Full names indexed by Period.
[[gnu::visibility("hidden")]] constexpr decltype(Term::periodNames) Term::periodNames{
    "None", "Zero", "Daily", "Weekly", "Monthly", "Yearly", "Quarterly", "Semi_Annual", "NIU"};

/// Letters in enum order. NONE and NIU have no term code.
[[gnu::visibility("hidden")]] constexpr std::string_view Term::periodCodes = "NZDWMYQS";

/// Z00 is the only code for the explicit zero period.
[[gnu::visibility("hidden")]] bool Term::representable(std::size_t period, int count) noexcept {
	static_assert(periodCodes.size() == PERIOD_NIU);
	return period > PERIOD_NONE && period < periodCodes.size() && count >= 0 && count <= 99 &&
	       (period != PERIOD_ZERO || count == 0);
}

Term::Term() : Term(PERIOD_DAILY, 0) {}

Term::Term(Period period, int step) : _period(period), _step(step) {}

Term::Term(const std::string &term) : Term(from_string(term)) {}

Term::Term(const Term &) noexcept = default;

Term &Term::operator=(const Term &) = default;

const Period &Term::period() const { return _period; }

void Term::set_period(Period period) { _period = period; }

// Retain the entry points for callers compiled with the previous headers.
[[gnu::used]] static constexpr auto stepEntry = &Term::step;
[[gnu::used]] static constexpr auto yearsEntry = &Term::years;

void Term::set_step(int step) { _step = step; }

double Term::frequency() const {
	const double base = periodsPerYear[periodIndex(_period)];
	return _step == 0 ? 0.0 : base / _step;
}

bool Term::is_negative() const { return _step < 0; }

bool Term::is_daily() const { return _period == PERIOD_DAILY; }

bool Term::is_weekly() const { return _period == PERIOD_WEEKLY; }

bool Term::is_monthly() const { return _period == PERIOD_MONTHLY; }

bool Term::is_yearly() const { return _period == PERIOD_YEARLY; }

bool Term::is_zero() const { return _period == PERIOD_ZERO; }

bool Term::is_semi_annual() const { return _period == PERIOD_SEMIANNUAL; }

bool Term::is_quarterly() const { return _period == PERIOD_QUARTERLY; }

int Term::checked_term_offset(std::int64_t value) {
	if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
		throw Error("ERROR: Term offset out of bounds");
	return static_cast<int>(value);
}

bool Term::same_period(TimeStamp date1, TimeStamp date2, Period period) {
	// The term convention compares the month number across years.
	if (period == PERIOD_MONTHLY)
		return DateTime::month(date1) == DateTime::month(date2);
	return DateTime::same_period(date1, date2, period);
}

TimeStamp Term::add_term(TimeStamp date, const Term &term, int numberOfTimes, int targetDay,
                         bool nearest) {
	return DateTime::add_term(date, term, numberOfTimes, targetDay, nearest);
}

TimeStamp Term::add_term(TimeStamp date, const Term &term, int numberOfTimes) {
	return DateTime::add_term(date, term, numberOfTimes);
}

TimeStamp Term::add_term(TimeStamp date, const Term &term) {
	return DateTime::add_term(date, term);
}

const std::string Term::to_s() const {
	if (!representable(_period, _step))
		throw Error("Term cannot be represented by a period and two digits");
	return {periodCodes[_period], static_cast<char>('0' + _step / 10),
	        static_cast<char>('0' + _step % 10)};
}

Term Term::from_string_positive_step(const std::string &input) { return from_string(input); }

Term Term::from_string(const std::string &input) {
	if (input.size() == 3 && DateTime::Parsing::asciiDigit(input[1]) &&
	    DateTime::Parsing::asciiDigit(input[2])) {
		const auto period = periodCodes.find(input[0]);
		const int count = 10 * (input[1] - '0') + (input[2] - '0');
		if (representable(period, count))
			return {static_cast<Period>(period), count};
	}
	throw Error("Expected an uppercase period and two digits, e.g. M03, D07 or Y10");
}

Term Term::from_dates(TimeStamp start, TimeStamp end) {
	int firstYear, firstMonth, firstDay;
	int lastYear, lastMonth, lastDay;
	DateTime::get_ymd(start, firstYear, firstMonth, firstDay);
	DateTime::get_ymd(end, lastYear, lastMonth, lastDay);
	if (firstDay == lastDay)
		return {PERIOD_MONTHLY, 12 * (lastYear - firstYear) + lastMonth - firstMonth};
	return {PERIOD_DAILY, static_cast<int>(DateTime::days_between(start, end))};
}

std::string Term::period_to_s(Period period) {
	return period == PERIOD_NONE ? "NONE" : periodToString(period);
}

Period Term::period_from_string(const std::string &period) {
	const auto text = DateTime::Parsing::trimAscii(period);
	for (std::size_t i = 0; i < periodNames.size(); ++i)
		if (DateTime::Parsing::asciiEqual(text, periodNames[i]))
			return static_cast<Period>(i);
	if (DateTime::Parsing::asciiEqual(text, "SemiAnnual"))
		return PERIOD_SEMIANNUAL;
	throw Error("Unknown term period: " + period);
}

std::ostream &operator<<(std::ostream &os, const Term &term) { return os << term.to_s(); }

std::istream &operator>>(std::istream &is, Term &term) {
	if (std::string text; is >> text)
		term = Term::from_string(text);
	return is;
}

const Period &Term::getPeriod() const { return period(); }

void Term::setPeriod(Period period) { set_period(period); }

int Term::getStep() const { return step(); }

void Term::setStep(int step) { set_step(step); }

double Term::getFrequency() const { return frequency(); }

double Term::getYears() const { return years(); }

bool Term::isNegative() const { return is_negative(); }

bool Term::isDaily() const { return is_daily(); }

bool Term::isWeekly() const { return is_weekly(); }

bool Term::isMonthly() const { return is_monthly(); }

bool Term::isYearly() const { return is_yearly(); }

bool Term::isZero() const { return is_zero(); }

bool Term::isSemiAnnual() const { return is_semi_annual(); }

bool Term::isQuarterly() const { return is_quarterly(); }

const std::string Term::toString() const { return to_s(); }

Term Term::fromStringPositiveStep(const std::string &input) {
	return from_string_positive_step(input);
}

Term Term::fromString(const std::string &input) { return from_string(input); }

Term Term::fromDates(TimeStamp start, TimeStamp end) {
	const auto interval = from_dates(start, end);
	if (interval._period != PERIOD_MONTHLY)
		return interval;
	const int months = interval._step;
	if (months == 0)
		return {PERIOD_ZERO, 0};
	if (months % 12 == 0)
		return {PERIOD_YEARLY, months / 12};
	if (months % 6 == 0)
		return {PERIOD_SEMIANNUAL, months / 6};
	return interval;
}

std::string Term::periodToString(Period period) {
	return std::string(periodNames[periodIndex(period)]);
}

Period Term::periodFromString(const std::string &period) { return period_from_string(period); }

} // namespace EFS
