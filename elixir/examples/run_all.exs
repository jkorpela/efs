# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : run_all.exs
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

if :code.is_loaded(EFS.Native) == false do
  Code.prepend_path(Path.expand("../../build/elixir/ebin", __DIR__))
end

files = Path.wildcard(Path.join(__DIR__, "*.exs")) -- [__ENV__.file]

if files == [], do: raise("No examples found")

failures =
  Enum.count(files, fn path ->
    IO.puts("\n== #{Path.basename(path)} ==")

    try do
      Code.eval_file(path)
      false
    rescue
      error ->
        IO.puts(:stderr, Exception.format(:error, error, __STACKTRACE__))
        true
    end
  end)

IO.puts("\n#{length(files)} examples, #{length(files) - failures} passed, #{failures} failed")
if failures > 0, do: System.halt(1)
