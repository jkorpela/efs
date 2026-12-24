###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : run_all.rb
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

# Run the native parity tests and all example programs.

require_relative "test_time_scale"
require_relative "test_time_edges"
require_relative "test_datetime"
require_relative "test_error"
require_relative "test_term"
require_relative "examples_test"

# A filtered Minitest run intentionally exercises only some reference values.
unless ARGV.any? { |arg| arg.match?(/\A(?:-n|-e|--name|--exclude)/) }
  Minitest.after_run do
    missing = OracleTest::EXPECTED.keys - OracleTest::USED.keys
    raise "Unverified C++ results #{missing.inspect}" unless missing.empty?

    puts "Checked #{OracleTest::USED.size} C++ reference values"
  end
end
