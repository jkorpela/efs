/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSDateParsing.hpp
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

/// @file EFSDateParsing.hpp
/// @brief Private ASCII operations for weekday names and calendar intervals.

#pragma once

#include <cstddef>
#include <string_view>

namespace EFS::DateTime::Parsing {

static constexpr bool asciiSpace(char ch) noexcept {
	return ch == ' ' || (ch >= '\t' && ch <= '\r');
}

static constexpr char asciiUpper(char ch) noexcept {
	return ch >= 'a' && ch <= 'z' ? static_cast<char>(ch - ('a' - 'A')) : ch;
}

static constexpr bool asciiDigit(char ch) noexcept { return ch >= '0' && ch <= '9'; }

static constexpr std::string_view trimAscii(std::string_view text) noexcept {
	while (!text.empty() && asciiSpace(text.front()))
		text.remove_prefix(1);
	while (!text.empty() && asciiSpace(text.back()))
		text.remove_suffix(1);
	return text;
}

static constexpr bool asciiEqual(std::string_view a, std::string_view b) noexcept {
	if (a.size() != b.size())
		return false;
	for (std::size_t i = 0; i < a.size(); ++i)
		if (asciiUpper(a[i]) != asciiUpper(b[i]))
			return false;
	return true;
}

} // namespace EFS::DateTime::Parsing
