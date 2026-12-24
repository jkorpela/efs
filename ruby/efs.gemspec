###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : efs.gemspec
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

# Refresh the vendored inputs only when packaging from the EFS checkout.
if File.file?(File.join(__dir__, "CMakeLists.txt"))
  system("python3", File.join(__dir__, "../bindings/prepare_packages.py"), "ruby", exception: true)
end

require_relative "lib/efs/version"

Gem::Specification.new do |spec|
  spec.name = "efs"
  spec.version = EFS::VERSION
  spec.authors = ["Juha Korpela"]
  spec.summary = "Civil dates, nanosecond timestamps and time-scale conversions"
  spec.description = "Native EFS date arithmetic, leap seconds, Julian dates and conversions between eight time scales."
  spec.homepage = "https://www.ecofinsys.com"
  spec.license = "MIT"
  spec.required_ruby_version = ">= 4.0", "< 5"
  spec.require_paths = ["lib"]
  spec.extensions = ["ext/efs/extconf.rb"]
  spec.files = %w[README.md EFSRuby.cpp ext/efs/extconf.rb native/VERSION] +
    Dir["lib/**/*.rb", "native/LICENSE*", "native/**/EFS*.{cpp,hpp,inc}"].sort
end
