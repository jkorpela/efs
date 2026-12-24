###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : extconf.rb
# Date    : 12/21/2026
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

require "mkmf"

abort "EFS requires CRuby 4" unless RUBY_ENGINE == "ruby" && RUBY_VERSION.start_with?("4.")

native = File.expand_path("../../native", __dir__)
$VPATH << "$(srcdir)/../.." << "$(srcdir)/../../native"
$INCFLAGS << ' -I"$(srcdir)/../../native" -I"$(srcdir)/../../native/bindings"'
$defs << "-DEFS_ENABLE_TIMESTAMP_CHECKS=1"
$CXXFLAGS << " -std=c++23 -O3 -g0 -pthread"
$LDFLAGS << " -pthread"
$srcs = ["EFSRuby.cpp"] + Dir.glob("EFS*.cpp", base: native).sort
create_makefile("efs/efs")
