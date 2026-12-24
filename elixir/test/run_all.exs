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

:ets.new(:efs_coverage, [:named_table, :public])
Code.require_file("test_helper.exs", __DIR__)

for path <- Path.wildcard(Path.join(__DIR__, "test_*.exs")),
    Path.basename(path) != "test_helper.exs" do
  Code.require_file(path)
end

%{failures: failures} = ExUnit.run()
missing = Enum.reject(Map.keys(EFS.Oracle.expected()), &:ets.member(:efs_coverage, &1))
if missing != [], do: raise("Missing C++ comparisons #{inspect(missing)}")
if failures > 0, do: System.halt(1)
IO.puts("Checked #{:ets.info(:efs_coverage, :size)} C++ reference values")
