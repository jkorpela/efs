###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : oracle.rb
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

require "json"
require "minitest/autorun"
require "open3"

# Prefer an explicit -I directory, then the standard in-tree CMake build.
$LOAD_PATH << File.expand_path("../../build/ruby", __dir__)

class OracleTest < Minitest::Test
  # CTest passes the exact executable. A gem contains no C++ test program.
  REFERENCE = if ARGV.first && !ARGV.first.start_with?("-")
    File.expand_path(ARGV.shift)
  elsif ENV.key?("EFS_REFERENCE")
    File.expand_path(ENV.fetch("EFS_REFERENCE"))
  else
    kind, file = $LOAD_PATH.resolve_feature_path("efs")
    if kind == :so && File.basename(File.dirname(file)) == "ruby"
      File.expand_path("../efs_reference", File.dirname(file))
    else
      File.expand_path("../../build/efs_reference", __dir__)
    end
  end

  unless File.file?(REFERENCE) && File.executable?(REFERENCE)
    abort <<~MESSAGE
      Missing or non-executable C++ test program #{REFERENCE}
      Run these commands from #{File.expand_path("../..", __dir__)}
        cmake -S . -B build -DEFS_BUILD_RUBY=ON -DBUILD_TESTING=ON
        cmake --build build --target efs_ruby efs_reference
        ruby ruby/test/run_all.rb
      To use an existing build, set EFS_REFERENCE to its efs_reference executable.
    MESSAGE
  end

  require_relative "../example_catalog"
  include EFS
  D = EFS::DateTime
  G = D::Gregorian
  T = EFS::Term

  def self.reference(*options)
    output, status = Open3.capture2(REFERENCE, *options)
    raise "C++ reference process failed" unless status.success?

    output.each_line.each_with_object({}) do |line, results|
      name, json = line.split("\t", 2)
      raise "Duplicate C++ result #{name}" if results.key?(name)

      results[name] = JSON.parse(json)
    end
  end

  # One native process supplies all deterministic expectations per test run.
  EXPECTED = reference("all").freeze

  USED = {}

  def compare(name, actual)
    expected = EXPECTED.fetch(name)
    USED[name] = true
    return assert_nil(actual, name) if expected.nil?

    # The probe prints doubles with enough precision for exact round trips.
    assert_instance_of expected.class, actual, name
    assert_equal expected, actual, name
  end

  # One Ruby invocation covers both C++ spellings of the same operation.
  def compare_spellings(name, actual)
    compare name, actual
    compare "#{name}.compat", actual
  end

  # Every bound method, including constructors, copy hooks and assignment
  # aliases, must have an individually selectable Minitest case.
  def self.covers(scope)
    define_method(:test_method_coverage) do
      entries = ExampleCatalog.entries.select { |entry| entry.scope == scope }
      tests = entries.map { |entry| "test_#{entry.name}".sub(/(?<!=)=\z/, "_assignment") }
      refute_empty tests
      assert_empty tests - self.class.runnable_methods, scope.name
    end
  end
end
