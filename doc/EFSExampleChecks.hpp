/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSExampleChecks.hpp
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

#pragma once
#include <EFSDateTime.hpp>
#include <algorithm>
#include <cmath>
#include <format>
#include <iostream>
#include <stdexcept>
#include <string>

namespace DT = EFS::DateTime;
using EFS::TimeStamp;

// Keep the example self-checking even in a Release build.
inline void check(bool condition, const char *message) {
	if (!condition)
		throw std::runtime_error(message);
}

// Show packed timestamps in a form that can be parsed again.
inline void printDate(const char *label, TimeStamp value, const char *expected) {
	// Omit the time at midnight and preserve fractional seconds at other times.
	const auto text = DT::to_s(value);
	std::cout << std::format("  {} = {} (expected {})\n", label, text, expected);
	check(text == expected, label);
}

// Use a mixed absolute and relative tolerance for floating point examples.
inline void checkValue(double value, double expected, const char *label) {
	check(std::abs(value - expected) <= 1e-10 * std::max(1.0, std::abs(expected)), label);
}
