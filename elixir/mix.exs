# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : mix.exs
# * Date    : 12/21/2026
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

defmodule EcoFinSys.EFS.MixProject do
  use Mix.Project

  # The Hex package already contains the source snapshot.
  if File.regular?(Path.join(__DIR__, "CMakeLists.txt")) do
    {_, 0} =
      System.cmd("python3", [Path.expand("../bindings/prepare_packages.py", __DIR__), "elixir"])
  end

  def project do
    [
      app: :ecofinsys_efs,
      version: File.read!("native/VERSION") |> String.trim(),
      elixir: "~> 1.16",
      description:
        "Civil dates, nanosecond timestamps and time-scale conversions",
      compilers: [:efs_native] ++ Mix.compilers(),
      test_pattern: "test_*.exs",
      test_load_filters: [~r{^test/test_(?!helper\.exs$).*\.exs$}],
      aliases: if(File.regular?("build_docs.exs"), do: [docs: &docs/1], else: []),
      package: [
        licenses: ["MIT"],
        links: %{"EcoFinSys" => "https://www.ecofinsys.com"},
        files: ~w(mix.exs README.md lib/efs.ex EFSElixir.cpp native),
        build_tools: ["mix"]
      ]
    ]
  end

  # Reuse the same examples and API extraction as the CMake documentation target.
  defp docs(_) do
    Mix.Task.run("compile")
    json = Path.join(Mix.Project.manifest_path(), "efs-api.json")
    {_, 0} = System.cmd("elixir", ["-pa", Mix.Project.compile_path(), "build_docs.exs", json])
    {output, 0} = System.cmd("python3", ["../bindings/build_docs.py", "elixir", "doc", json])
    Mix.shell().info(output)
  end
end

defmodule Mix.Tasks.Compile.EfsNative do
  use Mix.Task.Compiler

  @impl true
  def run(args) do
    destination = Path.join(Mix.Project.app_path(), "priv")
    path = Path.join(destination, "efs_nif.so")
    sources = ["EFSElixir.cpp" | Path.wildcard("native/EFS*.cpp")]
    inputs = ["mix.exs" | sources] ++ Path.wildcard("native/**/*.{hpp,inc}")

    if "--force" in args or Mix.Utils.stale?(inputs, [path]) do
      File.mkdir_p!(destination)
      headers = Path.join([to_string(:code.root_dir()), "usr", "include"])
      compiler = System.get_env("CXX", "c++")
      flags = ~w(-std=c++23 -O3 -fPIC -pthread -shared -DEFS_ENABLE_TIMESTAMP_CHECKS=1)
      flags = flags ++ ["-Inative", "-Inative/bindings", "-I" <> headers]
      # Replace the library only after the compiler and linker both succeed.
      case System.cmd(compiler, flags ++ sources ++ ["-o", path <> ".tmp"],
             stderr_to_stdout: true
           ) do
        {output, 0} ->
          if output != "", do: Mix.shell().info(output)
          File.rename!(path <> ".tmp", path)
          {:ok, []}

        {output, _} ->
          Mix.raise("Failed to build EFS with #{compiler}\n#{output}")
      end
    else
      {:noop, []}
    end
  end
end
