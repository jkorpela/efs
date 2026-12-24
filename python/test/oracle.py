# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : oracle.py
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

"""Direct native expected values and interface coverage checks."""
import json
import os
from pathlib import Path
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build"
override = os.environ.get("EFS_REFERENCE")
PROBE = Path(override).expanduser().resolve() if override else BUILD / "efs_reference"


def build_error(reason):
    raise SystemExit(
        f"{reason}\nRun these commands from {ROOT}\n"
        "  cmake -S . -B build -DEFS_BUILD_PYTHON=ON -DBUILD_TESTING=ON\n"
        "  cmake --build build --target efs_python efs_reference\n"
        "  python3 python/test/run_all.py\n"
        "For a custom build, set PYTHONPATH and EFS_REFERENCE to its matching paths."
    )


if not PROBE.is_file() or not os.access(PROBE, os.X_OK):
    build_error(f"Missing or non-executable C++ test program {PROBE}")

if override:
    # CTest sets PYTHONPATH. An explicit probe also allows testing a pip install.
    sys.path.append(str(PROBE.parent / "python"))
else:
    # Never pair a different installed edition with this checkout's reference values.
    from importlib.machinery import EXTENSION_SUFFIXES

    package = BUILD / "python/efs"
    if not any((package / ("_efs" + suffix)).is_file() for suffix in EXTENSION_SUFFIXES):
        build_error(f"Missing Python extension for this interpreter in {package}")
    sys.path.insert(0, str(package.parent))

import efs
from efs import _efs


def reference(*options):
    output = subprocess.check_output([PROBE, *options], text=True)
    values = {}
    for line in output.splitlines():
        name, value = line.split("\t", 1)
        if name in values:
            raise ValueError(f"Repeated native result {name}")
        values[name] = json.loads(value)
    return values

EXPECTED = reference("all")
METHODS = {name for name in dir(_efs) if not name.startswith("_") and name != "Error"
           and callable(getattr(_efs, name))}
USED = set()

class OracleTest(unittest.TestCase):
    def compare(self, name, value):
        expected = EXPECTED[name]
        USED.add(name)
        self.assertIs(type(value), type(expected), name)
        self.assertEqual(value, expected, name)

    def compare_spellings(self, name, value):
        self.compare(name, value)
        self.compare(name + ".compat", value)

    def rejection(self, call):
        with self.assertRaises(efs.Error) as caught:
            call()
        return caught.exception

    def check_method_coverage(self):
        prefix = self.scope.__name__.lower() + "_"
        methods = [key.removeprefix(prefix) for key in METHODS if key.startswith(prefix)]
        missing = [m for m in methods if not hasattr(self, "test_" + m)]
        if not methods or missing:
            raise AssertionError(f"Check {prefix} test coverage {missing}")
