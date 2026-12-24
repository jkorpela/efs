# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : build_docs.py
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

"""Render local, searchable HTML from native API documentation and runnable programs."""
from html import escape
import inspect
import json
import re
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]

def python_api():
    import efs
    from efs import _efs

    scopes = [efs, efs.DateTime, efs.DateTime.Gregorian, efs.Term, efs.Error, efs.DateTime.TimeScale]
    for scope in scopes:
        label = "efs" if scope is efs else "efs." + scope.__qualname__
        constants = {k: v for k, v in vars(scope).items() if k.isupper() and type(v) is int}
        methods = []
        if scope is not efs:
            prefix = scope.__name__.lower() + "_"
            for key in sorted(dir(_efs)):
                if not key.startswith(prefix) or not callable(getattr(_efs, key)):
                    continue
                name = key.removeprefix(prefix)
                attr = getattr(scope, name.removesuffix("_assignment"))
                if isinstance(attr, property):
                    setter = name.endswith("_assignment")
                    signature = name.removesuffix("_assignment") + (" = value" if setter else "")
                    documentation = inspect.getdoc(attr.fset if setter else attr.fget)
                else:
                    signature = name + str(inspect.signature(attr))
                    documentation = inspect.getdoc(attr)
                methods.append([name, signature, documentation])
        yield [label, constants, methods]

def example_sections(language):
    """Index the method sections inside each runnable header example."""
    suffix = "py" if language == "python" else "exs"
    sections = {}
    for path in sorted((ROOT / language / "examples").glob(f"*.{suffix}")):
        if path.stem == "run_all":
            continue
        preamble, *parts = re.split(r"^# Example (\w+)\n", path.read_text(), flags=re.MULTILINE)
        if not parts:
            raise ValueError(f"Empty example program {path}")
        imports = "\n".join(line for line in preamble.splitlines()
                            if line.startswith(("import ", "from ")))
        for key, section in zip(parts[::2], parts[1::2], strict=True):
            if key in sections:
                raise ValueError(f"Duplicate example {key} in {path}")
            # The initial comments describe the method. Keep the setup and result lines.
            code = section.strip().split("\n\n", 1)[1]
            sections[key] = (path, (imports + "\n\n" + code).strip())
    return sections

def render(language, groups, output):
    python = language == "python"
    sections = example_sections(language)
    count = len(sections)
    title = "EFS for " + language.capitalize()
    nav, articles = [], []
    files = set()
    for label, constants, methods in groups:
        links = []
        prefix = "_".join(label.split(".")[1:]).lower()
        if constants:
            items = "\n".join(f"{name} = {value}" for name, value in sorted(constants.items()))
            articles.append(f'<article id="{label}"><h2>{label} constants</h2><pre>{escape(items)}</pre></article>')
            links.append(f'<a href="#{label}">Constants</a>')
        for name, signature, doc in methods:
            anchor = label + "." + name
            path, code = sections.pop(f"{prefix}_{name}")
            files.add(path)
            if not doc or not code:
                raise ValueError(f"Missing documentation for {anchor}")
            links.append(f'<a href="#{anchor}">{escape(name)}</a>')
            cmd = "env PYTHONPATH=build/python python3" if python else "elixir -pa build/elixir/ebin"
            if python:
                cmd = "env " + cmd
            articles.append(f"""<article id="{anchor}"><small>{label}</small>
                <h2>{escape(signature)}</h2><p>{escape(doc)}</p>
                <pre>{escape(code)}</pre><code>{cmd} {path.relative_to(ROOT)}</code></article>""")
        nav.append(f'<h3>{label}</h3>{"".join(links)}')
    if sections:
        raise ValueError(f"Unmatched method examples {sorted(sections)}")
    output.mkdir(exist_ok=True, parents=True)
    html = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>TITLE</title><style>
body{margin:0 auto;max-width:1250px;display:grid;grid-template-columns:18rem 1fr;color:#153451;font:16px/1.55 system-ui}
nav{height:100vh;overflow:auto;position:sticky;top:0;padding:0 1rem;background:#f1f6fa}
a{display:block;color:#14566d;overflow-wrap:anywhere;text-decoration:none}
[hidden]{display:none!important}a:hover{text-decoration:underline}input{width:100%;padding:.6rem;position:sticky;top:0}
main{padding:1rem 2rem;min-width:0}article{border-top:1px solid #bdcfd6;padding:1.5rem 0}
pre{overflow:auto;padding:1rem;background:#102c40;color:#e3f6fc;border-radius:.4rem}
code,h2{overflow-wrap:anywhere}h2{margin:0;white-space:pre-wrap}small,code{color:#176757}p{white-space:pre-line}
@media(max-width:760px){body{display:block}nav{height:22vh;position:static}main{padding:.8rem}}
</style><nav><input type="search" placeholder="Filter methods" aria-label="Filter methods">NAVIGATION</nav>
<main><h1>TITLE</h1><p>METHODCOUNT methods in PROGRAMCOUNT runnable programs. Run commands from the project root after building.
The low 47 bits of a timestamp store nanoseconds since midnight. Day 1 is 1900-01-01. The last supported day is 2258-11-10.</p>ARTICLES</main>
<script>document.querySelector('input').oninput = event => {
 const q = event.target.value.toLowerCase();
 document.querySelectorAll('nav a,article').forEach(el => {
   el.hidden = !(el.id || el.hash).toLowerCase().includes(q);
 });
};</script></html>"""
    html = html.replace("TITLE", title).replace("METHODCOUNT", str(count))
    html = html.replace("PROGRAMCOUNT", str(len(files)))
    (output / "index.html").write_text(html.replace("NAVIGATION", "".join(nav)).replace("ARTICLES", "".join(articles)))
    print(f"Documented {count} methods from {len(files)} programs in {output / 'index.html'}")

if __name__ == "__main__":
    language, destination = sys.argv[1:3]
    groups = python_api() if language == "python" else json.loads(Path(sys.argv[3]).read_text())
    render(language, groups, Path(destination))
