###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : build_rdoc.rb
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

# The native registration helpers are templates that RDoc's C parser cannot
# resolve. Generate RDoc directives from the actual extension and the same
# annotated Ruby programs that run under CTest. No stub methods are loaded.
require "fileutils"
require "rdoc/rdoc"
require_relative "example_catalog"

DESCRIPTIONS = {
  EFS => "Native civil date, time and interval primitives.",
  EFS::DateTime => "Construct and query timestamps and shift civil dates.",
  EFS::DateTime::Gregorian => "Low-level Gregorian conversions used by EFS::DateTime. " \
                              "The Ruby binding checks inputs to the unchecked native decoders.",
  EFS::DateTime::TimeScale => "Scale-tagged epochs, UTC history, Julian dates, GPS and J2000. Hashes use string keys.",
  EFS::Term => "An interval with a period and a signed step. Use D, W, M, Q, S or Y and two " \
               "digits for days, weeks, months, quarters, half years or years. Z00 is the " \
               "explicit zero period. Use the numeric constructor for signed steps.",
  EFS::Error => "A StandardError raised when the native library rejects a date, term or calculation. " \
                "Rescue this exception to access the original diagnostic.",
}.freeze

# Use the C++ API comments for enum members and representation limits.
def constant_descriptions
  descriptions = {
    "FIRST_CALENDAR_YEAR" => "First year in the Easter table.",
    "LAST_CALENDAR_YEAR" => "Last year in the Easter table.",
    "PERIOD_NONE" => "No period selected.",
    "PERIOD_NIU" => "End marker for period codes.",
    "PERIOD_ZERO" => "Explicit zero period, written Z00.",
    "PERIOD_SEMIANNUAL" => "Six-month units."
  }
  Dir.glob(File.join(__dir__, "..", "EFS*.hpp")).each do |header|
    text = File.read(header)
    text.scan(/^\s*(\w+)(?: = \w+)?,?[ \t]+\/\/\/< (.+)$/) { |name, doc| descriptions[name] = doc }
    text.scan(/^\/\/\/ (.+)\ninline constexpr \w+ (\w+) =/) { |doc, name| descriptions[name] = doc }
  end
  descriptions
end

def describe_constant(name, value)
  case name
  when /^PERIOD_/ then "#{EFS::Term.period_to_s(value)} units."
  when /DAY$/ then "Weekday number for #{name.capitalize}. Sunday is 1."
  when /^(JANUARY|FEBRUARY|MARCH|APRIL|MAY|JUNE|JULY|AUGUST|SEPTEMBER|OCTOBER|NOVEMBER|DECEMBER)$/
    "Month number for #{name.capitalize}. January is 1."
  else raise "Missing description for #{name}"
  end
end

def document_example(out, example)
  _, marker, body = example.section.partition("# call-seq:\n")
  signatures, code = body.split("\n\n", 2)
  raise "Missing documentation in #{example.path}" if marker.empty? || code.nil?

  directive = example.singleton? ? "singleton-method" : "method"
  out.puts "# :#{directive}: #{example.name}", marker, signatures
  out.puts "#", "# Run from the project root with <tt>ruby -Ibuild/ruby ruby/examples/#{example.path}</tt>.", "#"
  out.puts '#   require "efs"'
  code.each_line(chomp: true) { |line| out.puts(line.empty? ? "#" : "#   #{line}") }
  out.puts
end

def write_reference(out)
  constants = constant_descriptions
  methods = ExampleCatalog.entries.group_by(&:scope)
  DESCRIPTIONS.each do |scope, description|
    out.puts "# #{description}"
    out.puts scope.is_a?(Class) ? "class #{scope.name} < #{scope.superclass}" : "module #{scope.name}"
    scope.constants(false).sort.each do |key|
      value = scope.const_get(key, false)
      next if value.is_a?(Module)

      doc = constants.fetch(key.to_s) { describe_constant(key.to_s, value) }
      out.puts "# #{doc}", "#{key} = #{value.inspect}", ""
    end
    entries = methods.fetch(scope, [])
    public_methods, copy_hooks = entries.partition { |e| e.method != :initialize_copy }
    public_methods.each { |e| document_example(out, e) }
    # Keep the last method directive separate from RDoc's visibility change.
    out.puts "# Private copy hooks", "private", "" unless copy_hooks.empty?
    copy_hooks.each { |e| document_example(out, e) }
    out.puts "end", ""
  end
end

# A directive that RDoc attaches to the wrong declaration can disappear
# without a warning. Check each name and receiver before emitting HTML.
class EFSReference < RDoc::RDoc
  def generate
    ExampleCatalog.entries.each do |entry|
      scope = store.find_class_or_module(entry.scope.name)
      item = scope.method_list.find do |method|
        method.name == entry.name.to_s && method.singleton == entry.singleton?
      end
      raise "RDoc missed #{entry.key} in #{entry.path}" unless item&.documented?

      # RDoc otherwise offers a Source button containing only the line
      # number of a generated comment. The native code lives in EFSRuby.cpp.
      def item.token_stream = nil
    end
    super
  end
end

build = File.expand_path(ARGV.fetch(0))
source = File.join(build, "rdoc-source")
FileUtils.mkdir_p(source)
File.open(File.join(source, "efs.rb"), "w") { |out| write_reference(out) }
guide = File.read(File.join(__dir__, "guide.rdoc"))
File.write(File.join(source, "guide.rdoc"), guide.split("\n\n", 2).last)
Dir.chdir(source) do
  EFSReference.new.document([
    "--all", "--force-update", "--title", "EFS for Ruby 4", "--main", "guide.rdoc",
    "--output", File.join(build, "rdoc"), "guide.rdoc", "efs.rb"
  ])
end
