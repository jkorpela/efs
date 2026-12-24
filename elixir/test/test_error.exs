# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : test_error.exs
# * Date    : 12/18/2026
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

Code.require_file("test_helper.exs", __DIR__)

defmodule EFS.TestError do
  use ExUnit.Case
  import EFS.Oracle

  test "new" do
    compare("error.default", Exception.message(EFS.Error.new()))
    compare("error.specific", Exception.message(EFS.Error.new("Missing trade date")))
  end

  test "why" do
    compare("error.default", EFS.Error.why(EFS.Error.new()))
    compare("error.embedded", EFS.Error.why(EFS.Error.new("a\0b")))
  end

  test "to_s" do
    compare("error.specific", EFS.Error.to_s(EFS.Error.new("Missing trade date")))
  end

  test "from_stream" do
    compare("error.stream_message", EFS.Error.why(EFS.Error.from_stream("Invalid row 7")))

    assert_raise ArgumentError, fn ->
      EFS.Error.from_stream(nil)
    end
  end

  test "to_char" do
    compare("error.stream", EFS.Error.to_char(EFS.Error.from_stream("Invalid row 7")))
    compare("error.c_string", EFS.Error.to_char(EFS.Error.new("a\0b")))
  end

  test "native_exceptions" do
    compare(
      "badDate",
      Exception.message(assert_raise(EFS.Error, fn -> EFS.DateTime.date(20_240_230) end))
    )

    compare("badTerm", Exception.message(assert_raise(EFS.Error, fn -> EFS.Term.new("3M") end)))
  end

  test "native method coverage" do
    check_method_coverage(__MODULE__, "error")
  end
end
