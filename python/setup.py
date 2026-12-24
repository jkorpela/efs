# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : setup.py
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

"""Compile the same extension for pip installs and binary wheels."""

from pathlib import Path
import subprocess
import sys

from setuptools import Extension, setup

# Only the monorepo has CMakeLists.txt. Published archives are self-contained.
if Path("CMakeLists.txt").is_file():
    subprocess.run([sys.executable, "../bindings/prepare_packages.py", "python"], check=True)

native = Path("native")
setup(ext_modules=[
    Extension(
        "efs._efs",
        sources=["EFSPython.cpp", *sorted(str(p) for p in native.glob("EFS*.cpp"))],
        include_dirs=["native", "native/bindings"],
        depends=sorted(str(p) for p in native.rglob("EFS*") if p.suffix in {".inc", ".hpp"}),
        language="c++",
        define_macros=[("EFS_ENABLE_TIMESTAMP_CHECKS", "1")],
        extra_compile_args=["-std=c++23", "-O3", "-g0", "-pthread", "-fvisibility=hidden"],
        extra_link_args=["-pthread"],
    ),
])
