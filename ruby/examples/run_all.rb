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

# Run from any directory. An explicit -I path takes precedence over the local build.
$LOAD_PATH << File.expand_path("../../build/ruby", __dir__)
require "efs"

files = Dir.glob("*.rb", base: __dir__) - [File.basename(__FILE__)]
abort "No Ruby examples found in #{__dir__}" if files.empty?

failed = 0
files.each do |file|
  puts "\n== #{file} =="
  # Use a fresh namespace for each program and load the native library only once.
  load File.join(__dir__, file), true
rescue StandardError, ScriptError, SystemExit => error
  next if error.is_a?(SystemExit) && error.success?

  failed += 1
  $stdout.flush
  warn "#{file} failed (#{error.class}) #{error.message}"
end

puts "\n#{files.size} examples, #{files.size - failed} passed, #{failed} failed"
exit 1 unless failed.zero?
