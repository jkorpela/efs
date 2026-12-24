###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : test_error.rb
# Date    : 12/17/2026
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

require_relative "oracle"

class TestError < OracleTest
  covers EFS::Error

  def test_new
    compare "error.default", EFS::Error.new.message
    compare "error.specific", EFS::Error.new("Missing trade date").message
  end

  def test_why
    compare "error.default", EFS::Error.new.why
    compare "error.embedded", EFS::Error.new("a\0b").why
  end

  def test_to_s
    compare "error.specific", EFS::Error.new("Missing trade date").to_s
  end

  def test_from_stream
    compare "error.stream_message", EFS::Error.from_stream("Invalid row 7").why
    assert_raises(TypeError) { EFS::Error.from_stream(nil) }
  end

  def test_to_char
    compare "error.stream", EFS::Error.from_stream("Invalid row 7").to_char
    compare "error.c_string", EFS::Error.new("a\0b").to_char
  end

  def test_native_exceptions
    compare "badDate", assert_raises(EFS::Error) { D.date(20240230) }.message
    compare "badTerm", assert_raises(EFS::Error) { T.new("3M") }.message
  end
end
