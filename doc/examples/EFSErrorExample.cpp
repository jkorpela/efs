/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSErrorExample.cpp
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

/// @file EFSErrorExample.cpp
/// Handle EFS errors and access diagnostics.
#include "../EFSExampleChecks.hpp"
#include <EFSError.hpp>
#include <sstream>

static void diagnostics() {
	std::cout << "\nError reporting\n";
	{
		// Create an error with the library's default diagnostic.
		const EFS::Error unspecified; // "ERROR: Unspecified error"
		// Borrow the diagnostic as a string reference while the error is alive.
		const auto &message = unspecified.why(); // "ERROR: Unspecified error"
		check(message == "ERROR: Unspecified error", "default error message");
		std::cout << "  Default message = " << message << '\n';
		// Leaving this scope invokes EFS::Error::~Error() automatically.
	}

	// Supply a specific diagnostic as a string.
	const EFS::Error missing("Missing settlement date"); // "Missing settlement date"
	// Copy the diagnostic into a string that can outlive the exception.
	const std::string saved = missing.to_s(); // "Missing settlement date"
	check(saved == "Missing settlement date", "copied error message");
	std::cout << "  Saved message = " << saved << '\n';

	std::ostringstream detail;
	detail << "Invalid trade date on row " << 7;
	// Capture a diagnostic assembled in an output string stream.
	const EFS::Error rowError(detail); // "Invalid trade date on row 7"
	// Borrow a null-terminated string for a C API while rowError remains alive.
	const char *cMessage = rowError.toChar(); // "Invalid trade date on row 7"
	check(std::string(cMessage) == "Invalid trade date on row 7", "stream error message");
	std::cout << "  Row message = " << cMessage << '\n';

	try {
		// Request checked construction of an impossible date to trigger EFS::Error.
		(void)DT::date(2024, 2, 30); // EFS::Error
	} catch (const EFS::Error &error) {
		// Read the reason supplied by the failed date calculation.
		const auto &reason = error.why(); // "ERROR: Illegal date"
		check(reason == "ERROR: Illegal date", "invalid date message");
		std::cout << "  Expected rejection = " << reason << '\n';
		return;
	}
	throw std::runtime_error("February 30 unexpectedly accepted");
}

int main() { diagnostics(); }
