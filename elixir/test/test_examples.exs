# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : test_examples.exs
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

defmodule EFS.TestExamples do
  use ExUnit.Case
  import ExUnit.CaptureIO
  @dir Path.expand("../examples", __DIR__)
  @examples (for name <- EFS.Oracle.methods() do
               prefix = case hd(String.split(name, "_", parts: 2)) do
                 group when group in ["gregorian", "timescale"] -> "datetime_"
                 _ -> ""
               end
               {prefix <> name, String.to_existing_atom(name)}
             end)
  @files ~w(datetime.exs datetime_calc.exs error.exs term.exs time_scale.exs)
  @sections (for file <- @files,
                 section <- tl(Regex.split(~r/^# Example /m, File.read!(Path.join(@dir, file)))) do
               [key, code] = String.split(section, "\n", parts: 2)
               {key, {file, code}}
             end)

  test "example inventory" do
    paths = Path.wildcard(Path.join(@dir, "**/*.exs"))
    files = Enum.map(paths, &Path.relative_to(&1, @dir))
    assert @files == Enum.sort(files -- ["run_all.exs"])
    assert Enum.sort(Enum.map(@sections, &elem(&1, 0))) == Enum.sort(Enum.map(@examples, &elem(&1, 0)))
  end

  test "snake_case API" do
    for method <- EFS.Oracle.methods() do
      assert method =~ ~r/^[a-z][a-z0-9]*(_[a-z0-9]+)*$/
    end
  end

  test "run all examples" do
    output = capture_io(fn -> Code.eval_file(Path.join(@dir, "run_all.exs")) end)
    files = for [_, file] <- Regex.scan(~r/^== (.+) ==$/m, output), do: file
    assert files == @files
    count = length(files)
    assert String.ends_with?(output, "#{count} examples, #{count} passed, 0 failed\n")
  end

  for {key, method} <- @examples do
    {file, section} = Map.fetch!(Map.new(@sections), key)
    test key do
      path = Path.join(@dir, unquote(file))
      code = unquote(section)
      expected = for [_, line] <- Regex.scan(~r/# => ([^\n]*)/, code), do: String.trim(line)
      assert expected != []

      # Trace the named NIF so a program printing a literal cannot pass.
      mfa = {EFS.Native, unquote(method), 1}
      :erlang.trace_pattern(mfa, true, [:call_count])

      try do
        actual = capture_io(fn -> Code.eval_string(code, [], file: path) end)
        assert {:call_count, count} = :erlang.trace_info(mfa, :call_count)
        assert count > 0
        assert actual == Enum.join(expected, "\n") <> "\n"
      after
        :erlang.trace_pattern(mfa, false, [:call_count])
      end
    end
  end
end
