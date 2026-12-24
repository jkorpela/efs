/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSTermExample.cpp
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

/// @file EFSTermExample.cpp
/// Create, validate, shift and serialize terms.
#include "../EFSExampleChecks.hpp"
#include <EFSDateTimeCalc.hpp>
#include <EFSTerm.hpp>
#include <array>
#include <sstream>

static void termAccessors() {
	std::cout << "\nTerm accessors and date inference\n";

	// Start with the default daily term and a zero step.
	EFS::Term schedule; // D00
	// Check the starting unit before editing the schedule.
	const bool daily = schedule.isDaily(); // true
	// Change to monthly units without changing the step.
	schedule.setPeriod(EFS::PERIOD_MONTHLY); // M00
	// Set the interval between payments to three months.
	schedule.setStep(3); // M03
	// Read the new unit.
	const auto unit = schedule.getPeriod(); // PERIOD_MONTHLY
	// Read the number of months in the interval.
	const int step = schedule.getStep(); // 3
	// Look up the full name of the monthly period.
	const auto name = EFS::Term::periodToString(unit); // "Monthly"
	// Convert the display name back to a period.
	const auto recovered = EFS::Term::periodFromString(name); // PERIOD_MONTHLY
	// Compute the number of payments per year.
	const double frequency = schedule.getFrequency(); // 4
	// Express the payment interval in years.
	const double years = schedule.getYears(); // 0.25
	// Check the product before storing a repeated interval in an int.
	const int months = EFS::Term::checked_term_offset(2LL * step); // 6
	check(name == "Monthly" && step == 3 && daily && unit == recovered && months == 6 &&
	          frequency == 4 && years == 0.25,
	      "payment interval");

	// Parse an explicit quarter and preserve its unit.
	const auto quarter = EFS::Term::fromString("Q01"); // Q01
	// Test whether the term was specified in quarters.
	const bool quarterly = quarter.isQuarterly(); // true
	// Read a positive ten-year interval.
	const auto decade = EFS::Term::fromStringPositiveStep("Y10"); // Y10
	// Check the year unit.
	const bool yearly = decade.isYearly(); // true
	// Change the unit to weeks using the snake-case setter.
	schedule.set_period(EFS::PERIOD_WEEKLY); // W03
	// Specify a backward shift of two weeks.
	schedule.set_step(-2); // a step of -2 weeks
	// Check the new unit.
	const bool weekly = schedule.isWeekly(); // true
	// Check the direction of the shift.
	const bool backward = schedule.isNegative(); // true
	// Create a term with a six-month unit.
	const EFS::Term halfYear(EFS::PERIOD_SEMIANNUAL); // S01
	// Test the six-month unit.
	const bool semiannual = halfYear.isSemiAnnual(); // true
	check(quarterly && yearly && weekly && backward && semiannual, "term units");

	// Choose the first payment date.
	const auto start = DT::date(20240115); // 20240115
	// Apply the explicit quarter to get the payment date three months later.
	const auto payment = DT::add_term(start, quarter); // 20240415
	// Infer a monthly term from the two dates.
	const auto inferred = EFS::Term::fromDates(start, payment); // M03
	// Confirm that the inferred unit is months.
	const bool monthly = inferred.isMonthly(); // true
	// Write the three-month interval as M03.
	const auto code = inferred.toString(); // "M03"
	// Infer the zero period from two identical dates.
	const auto sameDay = EFS::Term::fromDates(start, start); // Z00
	// Test the explicit zero unit.
	const bool zero = sameDay.isZero(); // true
	check(monthly && code == "M03" && zero, "three-month interval");
	std::cout << "  Inferred term = " << code << '\n';
}

static void paymentSchedule() {
	std::cout << "\nPayment schedule and term streams\n";

	// Construct a three-month interval by giving the period before the step.
	const EFS::Term schedule(EFS::PERIOD_MONTHLY, 3); // M03
	// Read the stored period enumeration.
	const auto unit = schedule.period(); // PERIOD_MONTHLY
	// Read the signed step within that unit.
	const int step = schedule.step(); // 3
	// Find the number of these intervals in one year.
	const double frequency = schedule.frequency(); // 4
	// Express the interval as a fraction of a year.
	const double years = schedule.years(); // 0.25
	// Verify that the schedule is denominated in months.
	const bool monthly = schedule.is_monthly(); // true
	// Get the display name for the monthly unit.
	const auto name = EFS::Term::period_to_s(unit); // "Monthly"
	// Recover a period from its display name. The complete term code is M03.
	const auto recovered = EFS::Term::period_from_string(name); // PERIOD_MONTHLY
	check(name == "Monthly" && recovered == unit && monthly && step == 3 && frequency == 4 &&
	          years == 0.25,
	      "EFS::Term schedule");
	std::cout << "  " << name << " step " << step << " = " << frequency << " payments per year\n";

	// Parse seven calendar days with a zero-padded count.
	const EFS::Term sevenDays("D07"); // D07
	// Check that the interval is expressed in days.
	const bool daily = sevenDays.is_daily(); // true
	// Copy a term into a mutable object.
	EFS::Term copy(sevenDays); // D07
	// Parse a nonnegative one-year term.
	const auto annual = EFS::Term::from_string_positive_step("Y01"); // Y01
	// Replace the daily copy with the annual term.
	copy = annual; // Y01
	// Test the unit after assignment.
	const bool yearly = copy.is_yearly(); // true
	// Parse two weeks with an uppercase W and a two-digit count.
	const auto fortnight = EFS::Term::from_string("W02"); // W02
	// Check whether the step counts weeks.
	const bool weekly = fortnight.is_weekly(); // true
	// Express a backward shift using the numeric constructor.
	const EFS::Term lookback(EFS::PERIOD_WEEKLY, -2); // a step of -2 weeks
	// Read the direction of the interval.
	const bool backward = lookback.is_negative(); // true
	check(daily && yearly && backward && weekly, "EFS::Term units");

	// Create one explicit quarter.
	const EFS::Term quarter("Q01"); // Q01
	// Check for quarter units.
	const bool quarterly = quarter.is_quarterly(); // true
	// Create one explicit half year.
	const EFS::Term half("S01"); // S01
	// Check for semiannual units.
	const bool semiannual = half.is_semi_annual(); // true
	// Create a term with the special zero unit.
	const EFS::Term noShift("Z00"); // Z00
	// Test for that unit independently of its step.
	const bool zero = noShift.is_zero(); // true
	check(quarterly && semiannual && zero, "special EFS::Term units");

	// Start a schedule on the 15th of January.
	const auto start = DT::date(20240115); // 20240115
	// Add the three-month interval once, without adjusting for holidays.
	const auto first = EFS::Term::add_term(start, schedule); // 20240415
	// Add two intervals to the original start date.
	const auto second = EFS::Term::add_term(start, schedule, 2); // 20240715
	// Select the 20th of the destination month for the second payment.
	const auto targeted = EFS::Term::add_term(start, schedule, 2, 20, false); // 20240720
	// Compare the month numbers of the regular and targeted July dates.
	const bool sameMonth = EFS::Term::same_period(second, targeted, EFS::PERIOD_MONTHLY); // true
	// Infer the three-month interval between the start and the first payment.
	const auto inferred = EFS::Term::from_dates(start, first); // M03
	printDate("First payment", first, "20240415");
	printDate("Second payment on day 20", targeted, "20240720");

	std::stringstream record;
	// Write the inferred term as a period and a two-digit count.
	record << inferred; // "M03"
	// Extract that term into a previously constructed object.
	record >> copy; // M03
	// Format the result with a two-digit step, producing M03.
	const auto code = copy.to_s(); // "M03"
	check(sameMonth && code == "M03", "EFS::Term stream round trip");
	std::cout << "  Stored term = " << code << '\n';
}

int main() {
	termAccessors();
	paymentSchedule();
}
