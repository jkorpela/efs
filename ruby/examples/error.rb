###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : error.rb
# Date    : 12/22/2026
# Author  : Juha Korpela
#
# SPDX-License-Identifier: MIT
#
###############################################################################
#
# This software is licensed under the MIT License. Permission is granted to
# use, copy, modify, merge, publish, distribute, sublicense, and sell copies
# of this software, subject to the terms and conditions of the MIT License.
# All copies or substantial portions of this software must retain the
# copyright and permission notices. For the full license text, see the
# accompanying LICENSE file or visit https://opensource.org/license/mit.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
#
###############################################################################

require "efs"

# Example error_from_stream
# call-seq:
#   EFS::Error.from_stream(text) -> EFS::Error
#
# Create an exception from the complete contents of a native string stream.

error = EFS::Error.from_stream("Invalid row 7")
p error.message # => "Invalid row 7"

# Example error_new
# call-seq:
#   EFS::Error.new() -> EFS::Error
#   EFS::Error.new(message) -> EFS::Error
#
# Construct a StandardError carrying an EFS diagnostic. Ruby calls the private
# initializer when constructing the exception.

p EFS::Error.new.why # => "ERROR: Unspecified error"
p EFS::Error.new("Missing trade date").message # => "Missing trade date"

# Example error_to_char
# call-seq:
#   error.to_char -> String
#
# Copy the C string diagnostic into Ruby. The first zero byte terminates this
# representation.

error = EFS::Error.new("Invalid row\0extra detail")
p error.to_char # => "Invalid row"

# Example error_to_s
# call-seq:
#   error.to_s -> String
#
# Return the diagnostic as a Ruby string, including any embedded zero bytes.

error = EFS::Error.new("Missing trade date")
p error.to_s # => "Missing trade date"

# Example error_why
# call-seq:
#   error.why -> String
#
# Read the diagnostic from an EFS exception. Rescue EFS::Error around calls that can
# reject their input.

g = EFS::DateTime::Gregorian
begin
  EFS::Term.new("M3")
rescue EFS::Error => error
  p error.why # => "Expected an uppercase period and two digits, e.g. M03, D07 or Y10"
end
