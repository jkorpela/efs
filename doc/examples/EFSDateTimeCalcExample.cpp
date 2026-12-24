/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSDateTimeCalcExample.cpp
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

/// @file EFSDateTimeCalcExample.cpp
/// Shift dates by days, weeks, months and years.
#include "../EFSExampleChecks.hpp"
#include <EFSDateTimeCalc.hpp>

static void civilShifts() {
	const auto lunch = DT::make(2024, 3, 1, 12, 30);
	// Add one calendar day to Friday, including the weekend.
	const auto saturday = DT::add_days(lunch, 1); // 20240302 at 12:30
	// Subtract the same number of days without a holiday adjustment.
	const auto friday = DT::sub_days(saturday, 1); // 20240301 at 12:30
	// Shift exactly two weeks, keeping the weekday and clock time.
	const auto fortnight = DT::add_weeks(friday, 2); // 20240315 at 12:30
	// Reverse the shift using the plain week overload.
	const auto earlier = DT::sub_weeks(fortnight, 2); // 20240301 at 12:30
	// Move to the preceding month and request its 31st, clamped to February 29.
	const auto febEnd = DT::sub_months(lunch, 1, 31, false); // 20240229 at 12:30
	// Select day 31 in the next month instead of carrying February's day 29 forward.
	const auto marEnd = DT::add_months(febEnd, 1, 31, false); // 20240331 at 12:30
	// Clamp a leap-day anniversary to February 28 in the following year.
	const auto anniversary = DT::add_years(febEnd, 1); // 20250228 at 12:30
	// Request the 29th explicitly when moving back into a leap year.
	const auto restored = DT::sub_years(anniversary, 1, 29, false); // 20240229 at 12:30
	check(friday == lunch && earlier == lunch && restored == febEnd, "civil shifts");
	printDate("Target day 31 in February", febEnd, "20240229T12:30:00.000");
	printDate("Target day 31 in March", marEnd, "20240331T12:30:00.000");
	printDate("First anniversary", anniversary, "20250228T12:30:00.000");
}

int main() { civilShifts(); }
