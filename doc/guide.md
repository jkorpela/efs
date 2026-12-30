<!--
/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : guide.md
* Date    : 12/17/2026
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
-->

# EFS date and time primitives

## Civil timestamps

Use @ref EFS::DateTime to construct and inspect @ref EFS::TimeStamp values.
Each unsigned 64-bit value stores a one-based Gregorian day in the high
17 bits and nanoseconds since midnight in the low 47 bits. Zero is invalid.
The range is January 1, 1900 through November 10, 2258 inclusive.
The integer carries no time zone or time scale.

The largest 17-bit day number is 131,071, exactly @ref EFS::DateTime::MAX_DATE.
A compile-time assertion protects that invariant. Validation rejects day zero
and times above 86,399,999,999,999 nanoseconds since midnight. This includes
invalid times on the last supported date.

Keeping the day in the high bits lets unsigned comparisons order valid
timestamps on the same civil timeline. Putting the time of day first would
sort midnight before the final nanosecond of the previous day. The 0.1.1
validation change keeps the 0.1.0 storage format.

Use @ref EFS::DateTime::days_between to compare civil dates. One nanosecond
across midnight counts as one calendar day. Use @ref EFS::Term to specify a
calendar interval, with an uppercase unit and two digits, such as M03.

~~~cpp
#include <EFSDateTimeCalc.hpp>

namespace DT = EFS::DateTime;
const auto start = DT::make_ns(2024, 1, 31, 12, 0, 0, 123456789);
const auto next = DT::add_months(start, 1); // February 29, same time of day
~~~

## Time scales and elapsed seconds

Use @ref EFS::DateTime::TimeScale::Epoch for a clock reading. Its scale and
leap-second flag must travel with the packed timestamp. Use
@ref EFS::DateTime::TimeScale::elapsed to measure SI time between events.
For example, the UTC day of December 31, 2016 lasted 86,401 seconds.

~~~cpp
#include <EFSTimeScale.hpp>

namespace TS = EFS::DateTime::TimeScale;
const auto leap = TS::parse(TS::Scale::UTC, "2016-12-31T23:59:60.123456789Z");
const auto tai = TS::convert(leap, TS::Scale::TAI); // 2017-01-01 00:00:36.123456789
~~~

UTC conversions use a dated leap-second history. For UT1, supply the
observation date and DUT1 in seconds in @ref EFS::DateTime::TimeScale::Context.
Supply a separate context for each endpoint if the corrections differ.
TDB defaults to a geocentric model. The caller can supply a measured or
modeled TDB minus TT offset in seconds. Split Julian dates preserve the scale
and separate the day from its fraction to reduce rounding.

## Examples

Each public header has a checked example in doc/examples. The Ruby,
Python and Elixir bindings use the same native arithmetic and compare
their results with a C++ reference program.
