<!--
/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : README.md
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

# EFS date and time primitives

EFS is a C++23 library with native bindings for Ruby, Python and Elixir.
It handles civil date arithmetic, nanosecond timestamps, leap seconds,
Julian dates and conversions between UTC, TAI, TT, UT1, GPS, TCG, TDB and TCB.

- **Civil timestamps** cover 1900-01-01 through 2258-11-10. Use the date
  functions for arithmetic on packed timestamps.
- **UTC conversions** use the bundled leap-second history from 1960-01-01
  through 2027-01-01 inclusive. Supply an updated history for later dates.
  Keep the scale and leap-second flag with the timestamp.
- **UT1 conversions** require the UTC date as YYYYMMDD and DUT1 in seconds.
  The default TDB correction is geocentric. All conversions run locally.

[Build and test](#build-and-test) · [Language bindings](#ruby-python-and-elixir) · [Ruby HTML reference](#ruby-html-reference)

## Changes in 0.1.1

Timestamp validation now rejects day zero and unused nanosecond values
without a redundant check on the maximum day. The existing 17-bit day and
47-bit clock fields are unchanged. Timestamps saved with 0.1.0 remain valid.
Rebuild C++ clients to pick up the updated inline validator.

## C++ API

| Header | Purpose | Example |
| --- | --- | --- |
| [EFSDateTime.hpp](EFSDateTime.hpp) | Construct, parse, format and inspect civil timestamps | [EFSDateTime](doc/examples/EFSDateTimeExample.cpp) |
| [EFSDateTimeCalc.hpp](EFSDateTimeCalc.hpp) | Shift civil dates and compare periods | [EFSDateTimeCalc](doc/examples/EFSDateTimeCalcExample.cpp) |
| [EFSTerm.hpp](EFSTerm.hpp) | Represent calendar intervals such as D07, M03 and Y10 | [EFSTerm](doc/examples/EFSTermExample.cpp) |
| [EFSTimeScale.hpp](EFSTimeScale.hpp) | Convert clock readings and measure elapsed SI time | [EFSTimeScale](doc/examples/EFSTimeScaleExample.cpp) |
| [EFSError.hpp](EFSError.hpp) | Handle invalid inputs | [EFSError](doc/examples/EFSErrorExample.cpp) |

## Build and test

Use CMake 3.20 or newer, a C++23 compiler and a build tool such as Make.
Run the commands from the source root. On Fedora, install the core build
tools and tcsh for the combined example runner with
`sudo dnf install cmake gcc-c++ make tcsh`.

~~~tcsh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 8
ctest --test-dir build --output-on-failure
./build/examples/EFSTimeScale
./build/efs_example
~~~

The tests cover the supported Gregorian date range, nanosecond arithmetic,
calendar intervals, leap seconds and time-scale conversions. If an ERFA
reference library is available, configure with `-DEFS_TEST_WITH_ERFA=ON`
to compare time conversions against it. Only the reference test links ERFA.

To install under your home directory and use the CMake package, run
`cmake --install build --prefix "$HOME/.local"`. In the consuming CMake
project, use `find_package(efs CONFIG REQUIRED)` and
`target_link_libraries(my_client PRIVATE efs::efs)`. Supply
`-DCMAKE_PREFIX_PATH="$HOME/.local"` when configuring that project.
Enable `EFS_BUILD_STATIC` for the additional `efs::efs_static` target.
Timestamp checks are enabled by default. Keep them enabled for untrusted
inputs. See the [guide](doc/guide.md) for the packed format and input rules.

## Ruby, Python and Elixir

| Binding | Package | Load | Examples |
| --- | --- | --- | --- |
| [Ruby](ruby/README.md) | `efs` | `require "efs"` | [Ruby programs](ruby/examples) |
| [Python](python/README.md) | `ecofinsys-efs` | `import efs` | [Python programs](python/examples) |
| [Elixir](elixir/README.md) | `ecofinsys_efs` | `alias EFS.DateTime` | [Elixir programs](elixir/examples) |

Enable any combination of the three bindings. Ruby needs CRuby 4 with
matching headers and Minitest for tests. Python needs CPython 3.10 or
newer and its headers. Elixir needs Elixir 1.16 or newer with Erlang/OTP
and `erl_nif.h`. Each extension uses the same C++ library in this build.

~~~tcsh
cmake -S . -B build -DEFS_BUILD_RUBY=ON -DEFS_BUILD_PYTHON=ON -DEFS_BUILD_ELIXIR=ON
cmake --build build --parallel 8
ctest --test-dir build --output-on-failure
ruby -Ibuild/ruby ruby/examples/run_all.rb
python3 python/examples/run_all.py
elixir elixir/examples/run_all.exs
~~~

Each program covers one header. Run the full suites to check that every
C++ reference value is used.

~~~tcsh
ruby -Ibuild/ruby ruby/test/run_all.rb
python3 python/test/run_all.py
elixir elixir/test/run_all.exs
~~~

The `-Ibuild/ruby` option puts the local Ruby extension first, even when
another installed gem provides `require "efs"`. Python and Elixir use
`build/python` and `build/elixir/ebin` by default. All three suites use
the C++ reference program in `build/efs_reference`.

For a separate CMake build, select its reference program and matching
extension together. For example, with a build directory named `build-custom`,
run these commands from the source root.

~~~tcsh
ruby -Ibuild-custom/ruby ruby/test/run_all.rb build-custom/efs_reference
env EFS_REFERENCE="$cwd/build-custom/efs_reference" PYTHONPATH="$cwd/build-custom/python" python3 python/test/run_all.py
env EFS_REFERENCE="$cwd/build-custom/efs_reference" elixir -pa build-custom/elixir/ebin elixir/test/run_all.exs
~~~

The standalone source packages include the C++ implementation and enable
timestamp checks. See [PACKAGING.md](PACKAGING.md) for release builds.

## Ruby HTML reference

The `rdoc` target builds the native Ruby extension and generates searchable
HTML from that extension and the annotated Ruby examples. It needs CRuby 4,
its development headers and RDoc. You can build it without installing the gem
or enabling Python and Elixir.

From the source root, run

~~~tcsh
cmake -S . -B build -DEFS_BUILD_RUBY=ON
cmake --build build --target rdoc --parallel 8
xdg-open build/ruby/rdoc/index.html
~~~

Open `build/ruby/rdoc/index.html` directly in a browser to read the guide
offline. Keep the entire `rdoc/` directory together when copying the HTML,
stylesheets and search index. Rebuild the `rdoc` target after changing the
[guide](ruby/guide.rdoc), examples or native Ruby methods.

## Other documentation and maintenance

| Reference | Build command | HTML entry point |
| --- | --- | --- |
| C++ | `cmake --build build --target docs` | `build/docs/html/index.html` |
| Python | `cmake --build build --target python_docs` | `build/python/docs/index.html` |
| Elixir | `cmake --build build --target elixir_docs` | `build/elixir/docs/index.html` |

The C++ reference requires Doxygen at configuration time. Enable each
language binding before building its documentation.

After changing time-scale methods or samples, build `efs_reference`
with testing and at least one binding enabled. Run
`python3 bindings/generate_time.py build/efs_reference` to refresh
the method list, wrappers, tests and examples. Rebuild and rerun the
suites before distributing a release.

## License and data

EFS is distributed under the [MIT license](LICENSE). Retain the
[ERFA notice](LICENSE.ERFA) with the geocentric TDB coefficients in
`EFSTdb.inc`.
