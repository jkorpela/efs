###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : examples_test.rb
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

require "minitest/autorun"
require_relative "../example_catalog"

class EFSExamplesTest < Minitest::Test
  def test_example_inventory
    files = Dir.glob("**/*.rb", base: ExampleCatalog::ROOT).sort - ["run_all.rb"]
    assert_equal ExampleCatalog.entries.map(&:key).sort, ExampleCatalog.sections.keys.sort
    assert_equal ExampleCatalog.entries.map(&:path).uniq.sort, files
  end

  def test_run_all
    output, errors = capture_io { load File.join(ExampleCatalog::ROOT, "run_all.rb"), true }
    expected = ExampleCatalog.entries.map(&:path).uniq.sort
    assert_empty errors
    assert_equal expected, output.scan(/^== (.+) ==$/).flatten.sort
    assert_equal "#{expected.size} examples, #{expected.size} passed, 0 failed", output.lines.last.chomp
  end

  def test_snake_case_api
    invalid = ExampleCatalog.entries.reject do |entry|
      entry.method == :== || entry.method.to_s.match?(/\A[a-z][a-z0-9]*(?:_[a-z0-9]+)*[!?=]?\z/)
    end
    assert_empty invalid.map(&:key)
  end

  ExampleCatalog.entries.each do |example|
    name = example.key.sub(/(?<!=)=\z/, "_assignment")
    define_method("test_#{name}") do
      expected = example.section.lines(chomp: true).filter_map do |line|
        line[/ # => (.+)$/, 1]
      end
      refute_empty expected, example.path

      # Check the alias actually used, including the two Ruby assignment methods.
      called = false
      trace = TracePoint.new(:c_call) do |event|
        called = true if event.defined_class == example.owner && event.callee_id == example.method
      end
      output, errors = capture_io do
        source = File.join(ExampleCatalog::ROOT, example.path)
        trace.enable { Module.new.module_eval(example.section, source) }
      end
      assert called, "#{example.path} did not call #{example.method}"
      assert_empty errors
      assert_equal expected, output.lines(chomp: true), example.path
    end
  end
end
