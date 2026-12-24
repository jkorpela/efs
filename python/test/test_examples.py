# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : test_examples.py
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

"""Check the programs, their native calls and every printed result."""
from contextlib import redirect_stdout
from io import StringIO
import re
import runpy
import sys
import unittest

from oracle import METHODS, ROOT, _efs

sys.path.insert(0, str(ROOT / "bindings"))
from build_docs import example_sections

EXAMPLES = ROOT / "python/examples"
SECTIONS = example_sections("python")

def example_name(name):
    group = name.partition("_")[0]
    if group in ("timescale", "gregorian"):
        return "datetime_" + name
    return name

class TestExamples(unittest.TestCase):
    def test_inventory(self):
        self.assertEqual(set(SECTIONS), {example_name(m) for m in METHODS})
        self.assertEqual({p.stem for p, _ in SECTIONS.values()},
                         {"datetime", "datetime_calc", "error", "term", "time_scale"})

    def test_snake_case_api(self):
        for method in METHODS:
            self.assertRegex(method, r"^[a-z][a-z0-9]*(_[a-z0-9]+)*$")

    def test_runner(self):
        output = StringIO()
        with redirect_stdout(output):
            runner = runpy.run_path(str(EXAMPLES / "run_all.py"))
            self.assertEqual(runner["main"](), 0)
        files = sorted({path.name for path, _ in SECTIONS.values()})
        self.assertEqual(re.findall(r"^== (.+) ==$", output.getvalue(), re.MULTILINE), files)
        count = len(files)
        self.assertEqual(output.getvalue().splitlines()[-1], f"{count} examples, {count} passed, 0 failed")

def example_test(method):
    def test(self):
        name = example_name(method)
        path, code = SECTIONS[name]
        expected = re.findall(r" # => (.+)$", code, flags=re.MULTILINE)
        output = StringIO()
        calls = set()

        def record(frame, event, function):
            if event == "c_call" and function.__module__ == _efs.__name__:
                calls.add(function.__name__)

        previous = sys.getprofile()
        try:
            sys.setprofile(record)
            with redirect_stdout(output):
                exec(compile(code, str(path), "exec"), {"__name__": "__main__", "__file__": str(path)})
        finally:
            sys.setprofile(previous)
        self.assertIn(method, calls)
        self.assertTrue(expected)
        self.assertEqual(output.getvalue().splitlines(), expected)
    return test

for method in sorted(METHODS):
    setattr(TestExamples, "test_" + method, example_test(method))

if __name__ == "__main__":
    unittest.main()
