/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : EFSError.hpp
* Date    : 2004/02/03 (01/30/2003) (2/13/1999)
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

/// @file EFSError.hpp
/// @brief Exception type for invalid input and unsupported operations.

#ifndef EFSERROR_GUARD_H
#define EFSERROR_GUARD_H

#include <iosfwd>
#include <string>

namespace EFS {

/// Library exception with an owned message. Catch by const reference and use why() for
/// diagnostics.
/// This type is independent of std::exception.
class Error {
public:
	/// Construct an error with the default unspecified-error message.
	Error();

	/// Copy the supplied message.
	explicit Error(const std::string &);

	/// Copy the current contents of the stream.
	explicit Error(std::ostringstream &);

	/// Release the stored message.
	virtual ~Error();

	/// Return the diagnostic message.
	const std::string &why() const;

	/// Return the same string as why().
	const std::string &to_s() const;

	/// Return a null-terminated message valid for the lifetime of this object.
	const char *toChar() const;

private:
	const std::string err; ///< Diagnostic owned by the exception.
};

} // namespace EFS

#endif
