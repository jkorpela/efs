<!--
/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : README.md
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
-->

# EcoFinSys EFS for Python

EFS provides civil date arithmetic, nanosecond timestamps, leap seconds,
Julian dates and conversions between UTC, TAI, TT, UT1, GPS, TCG, TDB and TCB.
The civil range runs from 1900-01-01 through 2258-11-10. Use date and time
functions for arithmetic on packed timestamps. A time-scale reading also
records the scale and whether the instant is in a leap second.

For UT1, supply the UTC date as YYYYMMDD and DUT1 in seconds. The default
TDB correction is geocentric. All conversions run locally.
The package includes the C++23 implementation and its coefficient table.
No separate EFS or ERFA installation is needed.

## Installation

Use CPython 3.10 or newer. Building from source needs matching Python
development headers and a C++23 compiler.

```tcsh
python3 -m pip install ecofinsys-efs
```

## Examples

```python
import efs

dt = efs.DateTime
start = dt.make_ns(2024, 7, 3, 15, 10, 11, 123456789)
# Add two calendar days, preserving the time of day.
result = dt.add_days(start, 2)
assert dt.to_s(result) == "20240705T15:10:11.123456789"

# Retain the inserted UTC second and all nine fractional digits.
ts = dt.TimeScale
utc = ts.parse("UTC", "2016-12-31T23:59:60.123456789Z")
assert ts.to_s(ts.convert(utc, "TAI")) == "2017-01-01T00:00:36.123456789"
```

EFS is released under the MIT license. The source archive includes
the license and third-party notices under `native/`.
