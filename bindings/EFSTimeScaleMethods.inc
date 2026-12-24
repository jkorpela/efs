/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSTimeScaleMethods.inc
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

EFS_TIME(datetime, fractional_day_of_year, 1, 2)
EFS_TIME(datetime, from_fractional_day_of_year, 2, 2)
EFS_TIME(datetime, parse_tle_epoch, 1, 1)
EFS_TIME(datetime, format_tle_epoch, 1, 1)
EFS_TIME(timescale, scale_from_string, 1, 1)
EFS_TIME(timescale, scale_name, 1, 1)
EFS_TIME(timescale, make, 4, 9)
EFS_TIME(timescale, parse, 2, 3)
EFS_TIME(timescale, to_s, 1, 2)
EFS_TIME(timescale, convert, 2, 3)
EFS_TIME(timescale, elapsed, 2, 4)
EFS_TIME(timescale, tai_minus_utc, 1, 2)
EFS_TIME(timescale, ut1_minus_utc, 2, 2)
EFS_TIME(timescale, tt_minus_ut1, 1, 2)
EFS_TIME(timescale, seconds_of_day, 1, 2)
EFS_TIME(timescale, utc_day_length, 1, 2)
EFS_TIME(timescale, julian_date, 1, 3)
EFS_TIME(timescale, from_julian_date, 1, 2)
EFS_TIME(timescale, julian_centuries, 1, 2)
EFS_TIME(timescale, seconds_since_j2000, 1, 3)
EFS_TIME(timescale, from_seconds_since_j2000, 1, 3)
EFS_TIME(timescale, gps_week, 1, 2)
EFS_TIME(timescale, from_gps_week, 1, 1)
EFS_TIME(timescale, tdb_minus_tt, 1, 1)
