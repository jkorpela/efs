# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : error.py
# * Date    : 12/22/2026
# * Author  : Juha Korpela
# *
# * SPDX-License-Identifier: MIT
# *
# *******************************************************************************
# *
# * This software is licensed under the MIT License. Permission is granted to
# * use, copy, modify, merge, publish, distribute, sublicense, and sell copies
# * of this software, subject to the terms and conditions of the MIT License.
# * All copies or substantial portions of this software must retain the
# * copyright and permission notices. For the full license text, see the
# * accompanying LICENSE file or visit https://opensource.org/license/mit.
# *
# * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# * THE SOFTWARE.
# *
# ******************************************************************************/

from pathlib import Path
import sys

if "efs" not in sys.modules:
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "build/python"))
import efs

# Example error_from_stream
# Create an exception from the complete contents of a native string stream.

error = efs.Error.from_stream("Invalid row 7")
print(str(error))  # => Invalid row 7

# Example error_new
# Construct an exception carrying the native diagnostic.

print(efs.Error.new().why())  # => ERROR: Unspecified error
print(str(efs.Error.new("Missing trade date")))  # => Missing trade date

# Example error_to_char
# Copy the C string diagnostic into Python. The first zero byte terminates this
# representation.

error = efs.Error.new("Invalid row\0extra detail")
print(error.to_char())  # => Invalid row

# Example error_to_s
# Return the diagnostic as a Python string, including any embedded zero bytes.

error = efs.Error.new("Missing trade date")
print(error.to_s())  # => Missing trade date

# Example error_why
# Read the diagnostic from an EFS exception. Catch efs.Error around calls that can reject
# their input.

try:
    efs.Term.new("M3")
except efs.Error as error:
    print(error.why())  # => Expected an uppercase period and two digits, e.g. M03, D07 or Y10
