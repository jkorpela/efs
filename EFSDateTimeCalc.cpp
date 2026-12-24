/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSDateTimeCalc.cpp
* Date    : 12/17/2026 (10/25/2018) (2/13/1999)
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

/// @file EFSDateTimeCalc.cpp
/// @brief Civil period comparisons and date shifts.

#include <EFSDateTimeCalc.hpp>

#include <EFSError.hpp>

#include <algorithm>
#include <limits>

namespace EFS::DateTime {

using namespace DateTime::Gregorian;

/// Reject a computed offset that cannot be represented by an int.
static int checkedInt(std::int64_t value) {
	if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
		throw Error("Date adjustment is outside the supported integer range");
	return static_cast<int>(value);
}

bool same_period(TimeStamp date1, TimeStamp date2, Period period) {
	require_decodable(date1);
	require_decodable(date2);
	switch (period) {
	case PERIOD_ZERO:
		return true;
	case PERIOD_DAILY:
		return start_of_day(date1) == start_of_day(date2);
	case PERIOD_WEEKLY:
		return (date1 / DATE_PART) / 7 == (date2 / DATE_PART) / 7;
	case PERIOD_YEARLY:
		return year_unchecked(date1) == year_unchecked(date2);
	case PERIOD_MONTHLY: {
		const auto a = decode_unchecked(date1);
		const auto b = decode_unchecked(date2);
		return a.year == b.year && a.month == b.month;
	}
	case PERIOD_SEMIANNUAL:
	case PERIOD_QUARTERLY: {
		const auto a = decode_unchecked(std::min(date1, date2));
		const auto b = decode_unchecked(std::max(date1, date2));
		const int distance = 12 * (b.year - a.year) + b.month - a.month;
		const int limit = period == PERIOD_QUARTERLY ? 3 : 6;
		return distance < limit || (distance == limit && b.day <= a.day);
	}
	default:
		throw Error("Unrecognised period in samePeriod");
	}
}

TimeStamp sub_days(const TimeStamp date, const int days) {
	return add_days(date, checkedInt(-static_cast<std::int64_t>(days)));
}

TimeStamp sub_weeks(const TimeStamp date, const int weeks, const int targetDay,
                    const bool nearest) {
	return add_weeks(date, checkedInt(-static_cast<std::int64_t>(weeks)), targetDay, nearest);
}

TimeStamp sub_months(const TimeStamp date, const int months, const int targetDay,
                     const bool nearest) {
	return add_months(date, checkedInt(-static_cast<std::int64_t>(months)), targetDay, nearest);
}

TimeStamp sub_years(const TimeStamp date, const int years, const int targetDay,
                    const bool nearest) {
	return add_years(date, checkedInt(-static_cast<std::int64_t>(years)), targetDay, nearest);
}

TimeStamp add_term(TimeStamp date, const Term &term, int numberOfTimes, int targetDay,
                   bool nearest) {
	const int units =
	    Term::checked_term_offset(static_cast<std::int64_t>(numberOfTimes) * term.step());
	switch (term.period()) {
	case PERIOD_DAILY:
		return add_days(date, units);
	case PERIOD_WEEKLY:
		return add_weeks(date, units, targetDay, nearest);
	case PERIOD_MONTHLY:
		return add_months(date, units, targetDay, nearest);
	case PERIOD_YEARLY:
		return add_years(date, units, targetDay, nearest);
	case PERIOD_SEMIANNUAL:
		return add_months(date, Term::checked_term_offset(6LL * units), targetDay, nearest);
	case PERIOD_QUARTERLY:
		return add_months(date, Term::checked_term_offset(3LL * units), targetDay, nearest);
	default:
		return date;
	}
}

TimeStamp add_term(const TimeStamp date, const Term &term, const int numberOfTimes) {
	return add_term(date, term, numberOfTimes, 0, false);
}

TimeStamp add_term(const TimeStamp date, const Term &term) {
	return add_term(date, term, 1, 0, false);
}

} // namespace EFS::DateTime
