/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSTerm.hpp
* Date    : 10/10/2018 (2004/02/03) (2/13/1999)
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

/// @file EFSTerm.hpp
/// @brief Period codes and signed terms for date calculations.

#pragma once

#include <EFSDateTime.hpp>
#include <EFSError.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>

namespace EFS {

/// Units for terms and date arithmetic.
/// PERIOD_ZERO is distinct from a zero step in another unit.
enum Period : int {
	PERIOD_NONE,
	PERIOD_ZERO,
	PERIOD_DAILY,
	PERIOD_WEEKLY,
	PERIOD_MONTHLY,
	PERIOD_YEARLY,
	PERIOD_QUARTERLY,
	PERIOD_SEMIANNUAL,
	PERIOD_NIU
};

/// A period and signed step used by DateTime. Text consists of an uppercase unit and two digits.
/// D, W, M, Q, S and Y denote days, weeks, months, quarters, half years and years.
/// M03 means three months. Counts run from 00 to 99. Z00 denotes the explicit zero period.
/// Use the numeric constructor for negative steps or counts greater than 99.
class Term {
public:
	/// @name Construction and access
	/// @{

	/// Create a daily term with a zero step.
	Term();

	/// Construct a signed step in the supplied units.
	Term(const Period period, const int step = 1);

	/// Parse an uppercase period and exactly two digits, for example M03.
	Term(const std::string &term);

	/// Copy a term.
	Term(const Term &) noexcept;

	/// Copy the period and step.
	Term &operator=(const Term &right);

	/// Compare the period and step as stored. M12 and Y01 are different terms.
	bool operator==(const Term &) const = default;

	/// Return the unit.
	const Period &period() const;

	/// Change the unit without rescaling the step.
	void set_period(Period period);

	/// Return the signed number of units.
	constexpr int step() const { return _step; }

	/// Replace the signed number of units.
	void set_step(int step);

	/// Return nominal periods per year divided by the step, or zero for a zero step.
	double frequency() const;

	/// Express the step in years, using 365.242 days or 52 weeks per year.
	double years() const {
		const double base = periodsPerYear[periodIndex(_period)];
		return base == 0.0 ? 0.0 : _step / base;
	}

	/// @}

	/// @name Period tests
	/// @{

	/// Test whether the step is negative.
	bool is_negative() const;

	/// Test for day units.
	bool is_daily() const;

	/// Test for week units.
	bool is_weekly() const;

	/// Test for month units.
	bool is_monthly() const;

	/// Test for year units.
	bool is_yearly() const;

	/// Test for the PERIOD_ZERO unit, independently of the step.
	bool is_zero() const;

	/// Test for six-month units.
	bool is_semi_annual() const;

	/// Test for three-month units.
	bool is_quarterly() const;

	/// @}

	/// @name Date arithmetic
	/// @{

	/// Narrow an offset to int or throw Error on overflow.
	static int checked_term_offset(std::int64_t value);

	/// Compare the dates using the specified period. The monthly rule compares month numbers
	/// only. Use DateTime::same_period() to include the year in a monthly comparison.
	static bool same_period(const TimeStamp date1, const TimeStamp date2, const Period period);

	/// Apply a multiple of the term with optional target weekday or day of month. Zero disables
	/// targeting.
	static TimeStamp add_term(const TimeStamp date, const Term &term, const int numberOfTimes,
	                          const int targetDay, const bool nearest);

	/// Apply a multiple of the term without targeting a day.
	static TimeStamp add_term(const TimeStamp date, const Term &term, const int numberOfTimes);

	/// Apply the term once.
	static TimeStamp add_term(const TimeStamp date, const Term &term);

	/// @}

	/// @name Conversion
	/// @{

	/// Format a term in exactly three characters, for example M03.
	/// @throws Error for a period or count that has no three-character representation.
	const std::string to_s() const;

	/// Read a strict term code using the same rules as from_string().
	static Term from_string_positive_step(const std::string &term);

	/// Read an uppercase period and two ASCII digits. Reject signs, spaces and other spellings.
	static Term from_string(const std::string &term);

	/// Use months for matching day numbers, including M00 for equal dates, otherwise use days.
	/// Use fromDates() to infer years, half years and the explicit zero period.
	static Term from_dates(const TimeStamp date_start, const TimeStamp date_end);

	/// Return the full period name, using NONE for PERIOD_NONE.
	static std::string period_to_s(const Period period);

	/// Parse a full period name without regard to case.
	static Period period_from_string(const std::string &term);

	/// Write the term to a stream.
	friend std::ostream &operator<<(std::ostream &os, const Term &term);

	/// Read a single whitespace-delimited term code. Invalid tokens leave the term unchanged.
	friend std::istream &operator>>(std::istream &is, Term &term);

	/// @}

	/// @name Camel-case methods
	/// @{

	/// Return the stored unit.
	const Period &getPeriod() const;

	/// Change the unit without rescaling the step.
	void setPeriod(const Period period);

	/// Return the signed number of units.
	int getStep() const;

	/// Replace the signed number of units.
	void setStep(const int step);

	/// Return nominal periods per year divided by the step, or zero for a zero step.
	double getFrequency() const;

	/// Express the step in nominal years, using 365.242 days or 52 weeks per year.
	double getYears() const;

	/// Test whether the step is negative.
	bool isNegative() const;

	/// Test for day units.
	bool isDaily() const;

	/// Test for week units.
	bool isWeekly() const;

	/// Test for month units.
	bool isMonthly() const;

	/// Test for year units.
	bool isYearly() const;

	/// Test for PERIOD_ZERO. A daily term with step zero still has period PERIOD_DAILY.
	bool isZero() const;

	/// Test for six-month units.
	bool isSemiAnnual() const;

	/// Test for three-month units.
	bool isQuarterly() const;

	/// Write the exact three-character term code, for example M06.
	/// @throws EFS::Error for a period or count that has no three-character representation.
	const std::string toString() const;

	/// Parse the same strict term code as fromString(). Zero is permitted.
	static Term fromStringPositiveStep(const std::string &term);

	/// Read an uppercase period and two ASCII digits. Reject signs, spaces and other spellings.
	static Term fromString(const std::string &term);

	/// Infer a signed term ignoring time of day. Equal days yield PERIOD_ZERO. Matching days of
	/// the month prefer years, half years, then months. Three months yield M03. Other intervals use days.
	static Term fromDates(TimeStamp startDate, TimeStamp endDate);

	/// Return the full period name, using None for PERIOD_NONE.
	static std::string periodToString(const Period period);

	/// Parse a full period name without regard to case.
	static Period periodFromString(const std::string &term);

	/// @}

private:
	/// Return a valid index into the period tables or throw Error.
	static std::size_t periodIndex(Period period) {
		const auto index = static_cast<std::size_t>(period);
		if (index >= periodsPerYear.size()) [[unlikely]]
			throw Error("Unknown term period");
		return index;
	}

	/// Check whether the unit and count have a three-character term code.
	static bool representable(std::size_t period, int count) noexcept;

	static const std::array<std::string_view, PERIOD_NIU + 1> periodNames;
	/// Nominal units in one year, indexed by Period.
	static constexpr std::array<double, PERIOD_NIU + 1> periodsPerYear{
	    0.0, 0.0, 365.242, 52.0, 12.0, 1.0, 4.0, 2.0, 0.0};
	static const std::string_view periodCodes;

	Period _period; ///< Unit of the signed step.
	int _step;      ///< Number of units, including the direction.
};

} // namespace EFS
