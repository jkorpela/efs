# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : error.exs
# * Date    : 12/22/2026
# * Author  : Juha Korpela
# *
# * SPDX-License-Identifier: MIT
# *
# *******************************************************************************
# *
# * This software is licensed under the MIT License. Permission is granted to
# * use, copy, modify, merge, publish, distribute, sublicense, and sell copies
# * of this software, subject to the terms and conditions of the MIT License.
# * All copies or substantial portions of this software must retain the
# * copyright and permission notices. For the full license text, see the
# * accompanying LICENSE file or visit https://opensource.org/license/mit.
# *
# * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# * THE SOFTWARE.
# *
# ******************************************************************************/

if :code.is_loaded(EFS.Native) == false do
  Code.prepend_path(Path.expand("../../build/elixir/ebin", __DIR__))
end

# Example error_from_stream
# Create an exception from the complete contents of a native string stream.

error = EFS.Error.from_stream("Invalid row 7")
IO.puts(Exception.message(error))  # => Invalid row 7

# Example error_new
# Construct an exception carrying the native diagnostic.

IO.puts(EFS.Error.why(EFS.Error.new()))  # => ERROR: Unspecified error
IO.puts(Exception.message(EFS.Error.new("Missing trade date")))  # => Missing trade date

# Example error_to_char
# Copy the C string diagnostic into Elixir. The first zero byte terminates this representation.

error = EFS.Error.new("Invalid row\0extra detail")
IO.puts(EFS.Error.to_char(error))  # => Invalid row

# Example error_to_s
# Return the diagnostic as a Elixir string, including any embedded zero bytes.

error = EFS.Error.new("Missing trade date")
IO.puts(EFS.Error.to_s(error))  # => Missing trade date

# Example error_why
# Read the diagnostic from an EFS exception. Rescue EFS.Error around calls that can reject
# their input.

try do
  EFS.Term.new("M3")
rescue
  error in EFS.Error ->
    IO.puts(EFS.Error.why(error))  # => Expected an uppercase period and two digits, e.g. M03, D07 or Y10
end
