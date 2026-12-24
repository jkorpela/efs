###############################################################################
#
# Copyright (c) 1999-2026 EcoFinSys LLC
#
# File    : example_catalog.rb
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

# Share the native method inventory between the example tests and RDoc.
require "efs"

module ExampleCatalog
  ROOT = File.join(__dir__, "examples")
  SCOPES = [
    EFS::DateTime, EFS::Term, EFS::Error, EFS::DateTime::Gregorian, EFS::DateTime::TimeScale
  ].freeze

  Entry = Data.define(:scope, :owner, :method, :key) do
    def name
      method == :initialize ? :new : method
    end

    def singleton?
      method == :initialize || owner == scope.singleton_class
    end

    def path
      ExampleCatalog.sections.fetch(key).first
    end

    def section
      ExampleCatalog.sections.fetch(key).last
    end
  end

  def self.sections
    @sections ||= begin
      index = {}
      (Dir.glob("*.rb", base: ROOT) - ["run_all.rb"]).each do |path|
        parts = File.read(File.join(ROOT, path)).split(/^# Example (\S+)\n/).drop(1)
        raise "No examples in #{path}" if parts.empty?
        parts.each_slice(2) do |key, body|
          raise "Duplicate example #{key}" if index.key?(key)
          index[key] = [path, body.strip]
        end
      end
      index
    end
  end

  def self.entries
    SCOPES.flat_map do |scope|
      prefix = scope.name.delete_prefix("EFS::").gsub("::", "_").downcase
      methods = scope.instance_methods(false) + scope.private_instance_methods(false)
      owners = {scope => methods, scope.singleton_class => scope.singleton_methods(false)}
      owners.flat_map do |owner, names|
        names.sort.map do |name|
          # Ruby calls the private initialize hook through the public constructor.
          file = name == :initialize ? "new" : name
          Entry.new(scope, owner, name, "#{prefix}_#{file}")
        end
      end
    end
  end
end
