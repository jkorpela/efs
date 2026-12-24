# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : test_helper.exs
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

root = Path.expand("../..", __DIR__)
override = System.get_env("EFS_REFERENCE")
reference = Path.expand(override || Path.join(root, "build/efs_reference"))

build_error = fn reason ->
  IO.puts(:stderr, """
  #{reason}
  Run these commands from #{root}
    cmake -S . -B build -DEFS_BUILD_ELIXIR=ON -DBUILD_TESTING=ON
    cmake --build build --target efs_elixir_modules efs_reference
    elixir elixir/test/run_all.exs
  For a custom build, set EFS_REFERENCE and use elixir -pa with its ebin directory.
  """)

  System.halt(1)
end

unless File.regular?(reference) and Bitwise.band(File.stat!(reference).mode, 0o111) != 0 do
  build_error.("Missing or non-executable C++ test program #{reference}")
end

# CTest sets the code path explicitly. Mix manages its own local extension.
unless override || Process.whereis(Mix.ProjectStack) do
  ebin = Path.join(root, "build/elixir/ebin")

  unless File.regular?(Path.join(ebin, "Elixir.EFS.Native.beam")) and
           File.regular?(Path.join(ebin, "efs_nif.so")) do
    build_error.("Missing Elixir extension in #{ebin}")
  end

  Code.prepend_path(ebin)
end

unless Code.ensure_loaded?(EFS.Native), do: build_error.("Cannot load EFS.Native")

# Mix manages its own run. Only the standalone coverage runner needs to
# explicitly disable ExUnit's normal exit hook.
if :ets.whereis(:efs_coverage) == :undefined do
  ExUnit.start()
else
  ExUnit.start(autorun: false)
end

defmodule EFS.Oracle do
  @moduledoc false
  import ExUnit.Assertions

  @reference reference

  def reference(options \\ []) do
    {text, 0} = System.cmd(@reference, options)

    for line <- String.split(text, "\n", trim: true), reduce: %{} do
      acc ->
        [name, data] = String.split(line, "\t", parts: 2)
        false = Map.has_key?(acc, name)

        value =
          case :json.decode(data) do
            :null -> nil
            result -> result
          end

        Map.put(acc, name, value)
    end
  end

  def clock(key), do: Map.fetch!(reference(["clock"]), key)
  def expected, do: :persistent_term.get(__MODULE__)
  def fetch(key), do: Map.fetch!(expected(), key)

  def compare(key, actual) do
    expected = fetch(key)

    assert actual === expected,
           "#{key} returned #{inspect(actual)}, expected #{inspect(expected)}"

    if :ets.whereis(:efs_coverage) != :undefined, do: :ets.insert(:efs_coverage, {key})
    :ok
  end

  def compare_spellings(key, actual) do
    compare(key, actual)
    compare(key <> ".compat", actual)
  end

  def methods do
    for {name, 1} <- EFS.Native.__info__(:functions), do: Atom.to_string(name)
  end

  def check_method_coverage(module, group) do
    prefix = group <> "_"
    methods = Enum.filter(methods(), &String.starts_with?(&1, prefix))
    assert methods != []
    functions = module.__info__(:functions)

    for name <- methods do
      method = String.replace_prefix(name, prefix, "")
      assert {:"test #{method}", 1} in functions
    end
  end
end

:persistent_term.put(EFS.Oracle, EFS.Oracle.reference(["all"]))
