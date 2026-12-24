/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSDateTimeCalc.hpp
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

/// @file EFSDateTimeCalc.hpp
/// @brief Civil calendar intervals and arithmetic.

#pragma once

#include <EFSDateTime.hpp>
#include <EFSTerm.hpp>

namespace EFS::DateTime {

/// Compare civil periods, ignoring time of day.
/// Weeks start on Sunday. Monthly comparisons include the year. Quarterly and semiannual
/// comparisons allow a span of up to three or six months respectively.
bool same_period(TimeStamp date1, TimeStamp date2, const Period period);

/// Subtract calendar days, preserving time.
TimeStamp sub_days(TimeStamp date, const int days);

/// Subtract weeks with optional weekday alignment.
TimeStamp sub_weeks(TimeStamp date, const int weeks, const int targetDay = 0,
                    const bool nearest = false);

/// Subtract months using the target and clamping rules of add_months().
TimeStamp sub_months(TimeStamp date, const int months, const int targetDay = 0,
                     const bool nearest = false);

/// Subtract years with an optional target day of the month.
TimeStamp sub_years(TimeStamp date, const int years, const int targetDay = 0,
                    const bool nearest = false);

/// Multiply the signed step by numberOfTimes, then shift with an optional day target.
TimeStamp add_term(TimeStamp date, const Term &term, const int numberOfTimes, const int targetDay,
                   const bool nearest);

/// Apply a multiple of the term without rolling.
TimeStamp add_term(TimeStamp date, const Term &term, const int numberOfTimes);

/// Apply one term. Daily terms count calendar days.
TimeStamp add_term(TimeStamp date, const Term &term);

} // namespace EFS::DateTime
