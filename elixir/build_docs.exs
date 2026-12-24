# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : build_docs.exs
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

# Extract the documentation and signatures from the same BEAM files users load.
modules = [
  {EFS, "efs"},
  {EFS.DateTime, "datetime"},
  {EFS.DateTime.Gregorian, "gregorian"},
  {EFS.Error, "error"},
  {EFS.Term, "term"},
  {EFS.DateTime.TimeScale, "timescale"}
]

constants = EFS.Native.constants()

groups =
  for {mod, group} <- modules do
    Code.ensure_loaded!(mod)
    prefix = group <> "_"
    size = byte_size(prefix)

    values =
      for {key, _} <- constants,
          <<^prefix::binary-size(^size), name::binary>> <- [Atom.to_string(key)],
          into: %{} do
        method = String.downcase(name)
        {method <> "()", apply(mod, String.to_existing_atom(method), [])}
      end

    {:docs_v1, _, _, _, _, _, docs} = Code.fetch_docs(mod)

    methods =
      for {{:function, name, _}, _, [signature], %{"en" => text}, _} <- docs,
          not Map.has_key?(values, Atom.to_string(name) <> "()") do
        {name, signature, text}
      end

    entries =
      for {name, clauses} <- Enum.group_by(methods, &elem(&1, 0)) do
        [{_, _, doc} | _] = clauses
        [Atom.to_string(name), Enum.map_join(clauses, "\n", &elem(&1, 1)), doc]
      end

    [inspect(mod), values, Enum.sort(entries)]
  end

[path] = System.argv()
File.write!(path, :json.encode(groups))
