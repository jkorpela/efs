<!--
/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : PACKAGING.md
* Date    : 12/23/2026
* Author  : Juha Korpela
*
* SPDX-License-Identifier: MIT
*
*******************************************************************************
*
* This software is licensed under the MIT License. Permission is granted to
* use, copy, modify, merge, publish, distribute, sublicense, and sell copies
* of this software, subject to the terms and conditions of the MIT License.
* All copies or substantial portions of this software must retain the
* copyright and permission notices. For the full license text, see the
* accompanying LICENSE file or visit https://opensource.org/license/mit.
*
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
* AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
* OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
* THE SOFTWARE.
*
******************************************************************************/
-->

# Building the language packages

All three packages read the release number from `VERSION`. Build from
a clean source copy. Run the tests and examples in [README.md](README.md)
first. Confirm the package names and version before uploading a release.

The packaging scripts call `bindings/prepare_packages.py` from the source
tree. It copies the required C++ sources, tables, headers and notices
into each package's generated `native/` directory. Keep these copies
out of version control. Packaged builds are self-contained and do not
require an installed EFS shared library. Each build needs a C++23 compiler.

Run each block from the project root. These commands build local archives.

## RubyGems

Use CRuby 4, matching development headers, RubyGems and Make.

~~~tcsh
cd ruby
gem build --strict efs.gemspec
cd ..
~~~

The result is `ruby/efs-VERSION.gem`. RubyGems compiles the
extension at installation. Load it with `require "efs"`.

If another installed gem provides the same feature, select efs before
loading it. Bundler selects it automatically when the Gemfile specifies
`gem "efs"`.

~~~ruby
gem "efs"
require "efs"
~~~

To publish the tested Ruby archive, run these commands from the project
root. The push command uploads the gem publicly.

~~~tcsh
cd ruby
gem signin --host https://rubygems.org
gem push --host https://rubygems.org "efs-`cat ../VERSION`.gem"
cd ..
~~~

## Python

Use CPython 3.10 or newer with development headers, `build` and `twine`.
Building a wheel from the source distribution checks that the archive
includes the native implementation.

~~~tcsh
cd python
python3 -m build
python3 -m twine check --strict dist/*
cd ..
~~~

The source distribution and wheel appear in `python/dist/`. Test the
wheel with its matching Python version and platform. A local Linux
wheel is for local testing. For PyPI, distribute the source archive
or build and verify wheels for the intended platform tags.

## Hex

Use Elixir 1.16 or newer, Erlang/OTP development headers, Mix and Hex.

~~~tcsh
cd elixir
mix hex.build
cd ..
~~~

The result is `elixir/ecofinsys_efs-VERSION.tar`. Mix compiles the
native extension when building the dependency.

## Release checks

Install each package in an isolated environment and run its examples
from the repository root. Compare the output to the expected values
in the source files. Check the expanded archives as well as the source
tree for private addresses, credentials and local paths. Include the
license and third-party notices with every distribution.
