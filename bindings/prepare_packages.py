# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : prepare_packages.py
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

"""Stage only the EFS source files used by the three standalone extensions."""

from pathlib import Path
import argparse
import re

ROOT = Path(__file__).resolve().parents[1]
LANGUAGES = ("ruby", "python", "elixir")
UNITS = ("DateTime", "DateTimeCalc", "Error", "Term", "TimeScale")
COMMON = [
    "VERSION", "LICENSE", "LICENSE.ERFA", "EFSTdb.inc", "EFSDateParsing.hpp",
    "bindings/EFSTimeScaleMethods.inc", "bindings/EFSTimeScaleOperations.hpp",
    *(f"EFS{unit}.{ext}" for unit in UNITS for ext in ("cpp", "hpp")),
]

def prepare(language):
    paths = set(COMMON)
    if language != "ruby":
        paths.update(("bindings/EFSConstants.inc", "bindings/EFSMethods.inc",
                      "bindings/EFSOperations.hpp"))
    target = ROOT / language / "native"
    # An unexpected file could be stale source or a local edit. Never ship it.
    extras = {str(p.relative_to(target)) for p in target.rglob("*") if p.is_file()} - paths
    if extras:
        raise SystemExit(f"Unexpected files in {target}: {sorted(extras)}")
    for name in sorted(paths):
        source, dest = ROOT / name, target / name
        dest.parent.mkdir(parents=True, exist_ok=True)
        data = source.read_bytes()
        if not dest.is_file() or dest.read_bytes() != data:
            dest.write_bytes(data)
            dest.chmod(0o644)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("language", choices=LANGUAGES, nargs="?")
    args = parser.parse_args()
    version = (ROOT / "VERSION").read_text().strip()
    if not re.fullmatch(r"(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)", version):
        parser.error("VERSION must contain a major.minor.patch release number")
    for language in ([args.language] if args.language else LANGUAGES):
        prepare(language)
