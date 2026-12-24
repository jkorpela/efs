# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : generate_time.py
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

"""Regenerate the date and time-scale bindings, examples and C++ parity tests.

Run from the source tree after building efs_reference. No external packages.
The method specification supplies public argument names, documentation,
example inputs and an optional output field. Test expectations always come
from the separately compiled C++ probe.
"""

from pathlib import Path
import json
import re
import subprocess
import sys
import textwrap

ROOT = Path(__file__).resolve().parents[1]
PROBE = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "build/efs_reference"

SCOPES = {
    "datetime": "DateTime",
    "timescale": "DateTime.TimeScale",
}

METHODS = """\
datetime fractional_day_of_year stamp ?split|Return the one-based civil day with its fraction. Set split to true for [day, nanoseconds since midnight].|stamp|
datetime from_fractional_day_of_year year ordinal|Pack a year and an ordinal given as a number or [day, nanoseconds since midnight].|2024, 60.5|text
datetime parse_tle_epoch text|Read YYDDD.dddddddd or columns 19 through 32 of a first TLE line into a UTC timestamp. Years span 1957 through 2056.|"00179.78495062"|text
datetime format_tle_epoch stamp|Round a UTC calendar timestamp to the nearest TLE tick of 864 microseconds.|satellite|
timescale scale_from_string name|Resolve a scale identifier or alias to its canonical string.|"TDT"|
timescale scale_name scale|Return the canonical time scale name.|"TT"|
timescale make scale year month day ?hour ?minute ?second ?nanosecond ?context|Construct an epoch with scale, integer stamp and leap_second fields. Omitted time fields default to zero.|"UTC", 2016, 12, 31, 23, 59, 60, 123456789|text
timescale parse scale text ?context|Parse calendar text into a scale-tagged epoch. UTC leap seconds preserve their label.|"UTC", "2017-01-01T12:00:00Z"|text
timescale to_s epoch ?context|Format an epoch with all nine fractional digits and a Z suffix for UTC.|leap|
timescale convert epoch target ?context|Convert the instant to another clock. UT1 requires a context with dated DUT1 in seconds.|utc, "UT1", context|text
timescale elapsed start_epoch end_epoch ?context ?end_context|Return elapsed SI time as [floor seconds, nanosecond remainder]. An optional fourth argument supplies a distinct end context.|leap, utc|0 1
timescale tai_minus_utc utc ?context|Return the atomic offset in seconds, including historical fractional drift.|utc|
timescale ut1_minus_utc utc context|Return DUT1 in seconds using the dated correction or daily interpolation.|utc, context|
timescale tt_minus_ut1 utc ?context|Return terrestrial time minus Earth rotation time in seconds. Supply dated DUT1.|utc, context|
timescale seconds_of_day epoch ?context|Return labeled seconds since midnight, including a possible UTC leap second.|leap|
timescale utc_day_length utc ?context|Return the length of this UTC date in labeled seconds.|leap|
timescale julian_date epoch ?origin ?context|Return a split Julian date with scale, origin, integer day and fraction. Origin defaults to JD and may be MJD.|utc, "MJD"|day fraction
timescale from_julian_date date ?context|Decode the split Julian date returned by julian_date without changing clocks.|jd|text
timescale julian_centuries epoch ?context|Compute Julian centuries of 36525 days from JD 2451545 in the given scale.|tt|
timescale seconds_since_j2000 epoch ?context ?split|Measure SI seconds since noon TT on January 1, 2000. Pass true for split to get [floor seconds, nanosecond remainder].|utc|
timescale from_seconds_since_j2000 seconds ?target ?context|Decode signed seconds or [floor seconds, nanosecond remainder] from J2000. The target defaults to TT.|0, "UTC"|text
timescale gps_week epoch ?context|Return [full GPS week, nanoseconds of week] without ten-bit truncation.|utc|0 1
timescale from_gps_week week|Decode a pair of full GPS week and nanoseconds of week into a GPS epoch.|week|text
timescale tdb_minus_tt tt|Evaluate geocentric TDB minus TT in seconds at a TT epoch.|tt|
"""

# Each additional call extends the existing method example and has its own test.
# The suffix identifies a direct C++ result. Output paths select fields for the
# example only. The test always compares the complete return value.
VARIANTS = """\
datetime_fractional_day_of_year.split|precise, true|0 1|Keep one nanosecond past noon as an integer. Print the ordinal and nanoseconds since midnight.
datetime_from_fractional_day_of_year.split|2024, [60, 43200000000001]|text|Restore leap day at one nanosecond past noon from the exact pair.
datetime_parse_tle_epoch.line|line|text|Extract the same timestamp directly from the first line of the Vanguard 1 elements.
datetime_format_tle_epoch.carry|boundary||Rounding a half tick forward at year end carries the epoch into 2000.
timescale_convert.atomic|leap, "TAI"|text|Convert the inserted UTC second to the continuous TAI clock.
timescale_elapsed.contexts|previous_ut1, ut1, leap_context, context|0 1|Use separate DUT1 samples for the two UT1 dates. The SI interval matches the UTC calculation.
timescale_utc_day_length.normal|utc||Compare the next ordinary UTC day with the day containing the leap second.
timescale_tai_minus_utc.leap|leap||The old offset still applies during the inserted second.
timescale_julian_date.leap|leap|day fraction|Use the default noon-based JD origin on a UTC day with 86,401 seconds.
timescale_from_julian_date.leap|leap_jd|text|Recover the inserted UTC second from both parts of its Julian date.
timescale_seconds_since_j2000.split|before, nil, true|0 1|Represent one nanosecond before J2000 as floor seconds and a positive remainder.
timescale_from_seconds_since_j2000.split|[-1, 999999999]|text|Decode one nanosecond before J2000 in the default TT scale.
timescale_gps_week.rollover|rollover|0 1|Preserve the full week and nanoseconds of week across the 2019 GPS counter rollover.
timescale_from_gps_week.rollover|[2048, 18000000001]|text|Decode a post-rollover GPS reading without losing the final nanosecond.
"""

def cases():
    variants = {}
    for line in VARIANTS.splitlines():
        key, args, output, comment = line.split("|")
        method, suffix = key.split(".")
        variants.setdefault(method, []).append((suffix, args, output, comment))
    for group, name, fields, minimum, doc, args, output in specs():
        key = f"{group}_{name}"
        samples = [("", args, output, "")]
        samples.extend(variants.pop(key, []))
        yield group, name, fields, minimum, doc, samples
    if variants:
        raise ValueError(f"Unknown methods {variants.keys()}")

# Include just the dependencies used by each independent program.
SETUP = {
    "precise": "DateTime.make_ns(2024, 2, 29, 12, 0, 0, 1)",
    "line": '"1 00005U 58002B   00179.78495062  .00000023  00000-0  28098-4 0  4753"',
    "boundary": "DateTime.make_ns(1999, 12, 31, 23, 59, 59, 999568000)",
    "before": 'DateTime.TimeScale.make("TT", 2000, 1, 1, 11, 59, 59, 999999999)',
    "rollover": 'DateTime.TimeScale.make("UTC", 2019, 4, 7, 0, 0, 0, 1)',
    "stamp": 'DateTime.make(2024, 2, 29, 12)',
    "satellite": 'DateTime.parse_tle_epoch("00179.78495062")',
    "utc": 'DateTime.TimeScale.parse("UTC", "2017-01-01T12:00:00Z")',
    "leap": 'DateTime.TimeScale.parse("UTC", "2016-12-31T23:59:60.123456789Z")',
    'context': '{"utc_date": 20170101, "dut1": 0.59072865}',
    "ut1": 'DateTime.TimeScale.convert(utc, "UT1", context)',
    "tt": 'DateTime.TimeScale.convert(utc, "TT")',
    "jd": 'DateTime.TimeScale.julian_date(utc, "MJD")',
    "week": "DateTime.TimeScale.gps_week(utc)",
    "leap_jd": "DateTime.TimeScale.julian_date(leap)",
    'leap_context': '{"utc_date": 20161231, "dut1": -0.40871789}',
    "previous_ut1": 'DateTime.TimeScale.convert(leap, "UT1", leap_context)',
}
FOLDERS = {"rb": "ruby", "exs": "elixir", "py": "python"}
HEADER = Path(__file__).read_text().splitlines()[:28]

def header(path):
    lines = HEADER
    if path.suffix == ".rb":
        lines = [
            "#" * 79 if line.startswith(("# /**", "# ***")) else line.replace("# *", "#", 1)
            for line in HEADER
        ]
    return "\n".join(lines).replace("generate_time.py", path.name) + "\n\n"

def specs():
    for line in METHODS.splitlines():
        signature, doc, args, output = line.split("|")
        group, name, *fields = signature.split()
        minimum = sum(not f.startswith("?") for f in fields)
        yield group, name, [f.strip("?") for f in fields], minimum, doc, args, output

def qualify(expr, lang):
    prefix = "efs." if lang == "py" else "EFS."
    text = re.sub(r'\bDateTime\.', prefix + 'DateTime.', expr)
    if expr.startswith("{") and lang != "py":
        text = (("%" if lang == "exs" else "") + text).replace('": ', '" => ')
    if lang == "rb":
        text = re.sub(r"\.(?=[A-Z])", "::", text)
    if lang == "py":
        text = re.sub(r"\btrue\b", "True", text)
        text = re.sub(r"\bnil\b", "None", text)
    return text

def invocation(group, name, arguments, lang):
    env = SETUP
    required = set(re.findall(r"\b[a-z_][a-z_0-9]*\b", arguments))
    for var in reversed(env):
        if var in required:
            required.update(re.findall(r"\b[a-z_][a-z_0-9]*\b", env[var]))
    setup = [f"{var} = {qualify(val, lang)}" for var, val in env.items() if var in required]
    call = qualify(f"{SCOPES[group]}.{name}({arguments})", lang)
    return setup, call

def readable(group, lang):
    return qualify(f"{SCOPES[group]}.to_s(result)", lang)

def display_field(lang, field, expected):
    expr = "result"
    if field:
        for key in field.split("."):
            if key.isdigit():
                expected = expected[int(key)]
                expr = f"Enum.at({expr}, {key})" if lang == "exs" else f"{expr}[{key}]"
            else:
                expected = expected[key]
                expr += f'["{key}"]'
    if isinstance(expected, float):
        digits = 15 if abs(expected) < 1e-4 else 12 if abs(expected) < 10 else 6
        expected = f"{expected:.{digits}f}"
        expr = {"rb": f'format("%.{digits}f", {expr})',
                "py": f'format({expr}, ".{digits}f")',
                "exs": f":erlang.float_to_binary({expr}, decimals: {digits})"}[lang]
    return expr, expected

SETUP_COMMENTS = {
    "context": "Supply the observed UT1 minus UTC offset in seconds for this UTC date.",
    "ut1": "Use UT1 for Earth rotation.",
    "tt": "Convert UTC to terrestrial time.",
}

def example(lang, group, name, fields, minimum, doc, samples, values):
    prefix = SCOPES[group].lower().replace(".", "_")
    display = {"py": "print", "exs": "IO.puts", "rb": "puts"}[lang]
    code = []
    initialized = set()
    for suffix, args, output, comment in samples:
        key = f"{group}_{name}" + (f".{suffix}" if suffix else "")
        setup, call = invocation(group, name, args, lang)
        if comment:
            code.extend(["", textwrap.fill(comment, 96, initial_indent="# ", subsequent_indent="# ")])
        for line in setup:
            var = line.split(" = ", 1)[0]
            if var not in initialized:
                if var in SETUP_COMMENTS:
                    code.append("# " + SETUP_COMMENTS[var])
                code.append(line)
                initialized.add(var)
        code.append(f"result = {call}")
        if output == "text":
            prints = [(readable(group, lang), values[key + ".text"])]
        else:
            prints = [display_field(lang, field, values[key]) for field in output.split() or [""]]
        for expr, expected in prints:
            code.append(f"{display}({expr})  # => {expected}")

    body = f"# Example {prefix}_{name}\n"
    if lang == "rb":
        signature = ", ".join(("[" + v + "]" if i >= minimum else v) for i, v in enumerate(fields))
        body += "# call-seq:\n#   " + qualify(f"{SCOPES[group]}.{name}({signature})", lang) + "\n#\n"
    body += textwrap.fill(doc, 96, initial_indent="# ", subsequent_indent="# ") + "\n\n"
    return body + "\n".join(code)

def write_examples(lang, sections):
    """Keep the hand-written civil date examples alongside the generated TLE calls."""
    for stem, snippets in sections.items():
        path = ROOT / FOLDERS[lang] / "examples" / f"{stem}.{lang}"
        body = "\n\n".join(snippets)
        if stem == "datetime":
            insert(path, None, body, "date examples")
            continue
        preamble = header(path).replace("12/21/2026", "12/22/2026")
        if lang == "rb":
            preamble += 'require "efs"\n\n'
        elif lang == "py":
            preamble += """from pathlib import Path
import sys

if "efs" not in sys.modules:
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "build/python"))
import efs

"""
        elif lang == "exs":
            preamble += """if :code.is_loaded(EFS.Native) == false do
  Code.prepend_path(Path.expand("../../build/elixir/ebin", __DIR__))
end

"""
        path.write_text(preamble + body + "\n")

def insert(path, anchor, generated, label, indent=""):
    source = path.read_text()
    start = indent + "# Generated by bindings/generate_time.py for " + label
    end = indent + "# End generated " + label
    block = start + "\n" + generated.rstrip() + "\n" + end + "\n\n"
    if start in source:
        i, j = source.index(start), source.index(end) + len(end)
        source = source[:i] + block + source[j:].lstrip("\n")
    elif anchor:
        assert source.count(anchor) == 1, (path, anchor)
        source = source.replace(anchor, block + anchor, 1)
    else:
        source = source.rstrip() + "\n\n" + block
    path.write_text(source.rstrip() + "\n")

def methods(group, lang):
    lines = []
    for g,name,fields,minimum,doc,_,_ in specs():
        if g != group:
            continue
        native = f"{group}_{name}"
        if lang == "py":
            defaults = {"hour":"0","minute":"0","second":"0","nanosecond":"0",
                        "split":"False","origin":'"JD"',"target":'"TT"',"start":"0"}
            signature = [v if i<minimum else v+"="+defaults.get(v,"None") for i,v in enumerate(fields)]
            lines.extend(["@staticmethod", f"def {name}({', '.join(signature)}):",
                          '    """' + doc + '"""'])
            for i in range(minimum,len(fields)):
                if fields[i] not in defaults and not any(v in defaults for v in fields[i+1:]):
                    condition = " and ".join(v+" is None" for v in fields[i:])
                    lines.append(f"    if {condition}:")
                    lines.append(f"        return _efs.{native}({', '.join(fields[:i])})")
            lines.append(f"    return _efs.{native}({', '.join(fields)})")
        else:
            lines.append(f'@doc "{doc}"')
            for i in range(minimum,len(fields)+1):
                args = ", ".join(fields[:i])
                lines.append(f"def {name}({args}), do: EFS.Native.{native}({{{args}}})")
        lines.append("")
    return "\n".join(lines)

def wrappers():
    for lang, file, anchor in [("py", "python/efs/__init__.py", "    class Gregorian:"),
                               ("exs", "elixir/lib/efs.ex", "defmodule EFS.DateTime do\n")]:
        path = ROOT / file
        if lang == "exs":
            anchor = next(s for s in path.read_text().splitlines(True) if 'def make_ns(year, month' in s)
            # Insert before the function documentation, keeping the attribute attached.
            anchor = path.read_text().split(anchor)[0].splitlines(True)[-1] + anchor
        indent = "    " if lang == "py" else "  "
        insert(path, anchor, textwrap.indent(methods("datetime",lang), indent), "dates", indent)
        if lang == "py":
            body = 'class TimeScale:\n    """Scale-tagged clocks, UTC, GPS and Julian dates."""\n\n'
            body += textwrap.indent(methods("timescale",lang), "    ")
            insert(path, anchor, textwrap.indent(body, "    "), "time scales","    ")
        else:
            body = ""
            for g,scope in list(SCOPES.items())[1:]:
                body += f'defmodule EFS.{scope} do\n  @moduledoc "Native {scope} calculations with EFS."\n'
                body += textwrap.indent(methods(g,lang), "  ") + "end\n\n"
            insert(path, None, body, "time scales")

def tests(lang):
    folder = ROOT / FOLDERS[lang] / "test"
    path = folder / f"test_time_scale.{lang}"
    body = header(path) + {
        "py": 'from oracle import OracleTest, efs\n\n\n',
        "rb": 'require_relative "oracle"\n\n',
        "exs": 'Code.require_file("test_helper.exs", __DIR__)\n\n',
    }[lang]
    for group, scope in SCOPES.items():
        suite = scope.split(".")[-1]
        indent = "    " if lang == "py" else "  "
        if group != "datetime":
            body += {"py": f"class Test{suite}(OracleTest):\n    scope = efs.{scope}\n\n    def test_method_coverage(self):\n        self.check_method_coverage()\n\n",
                     "rb": f"class Test{suite} < OracleTest\n  covers EFS::{scope.replace('.', '::')}\n\n",
                     "exs": f'defmodule EFS.Test{suite} do\n  use ExUnit.Case\n\n  test "method coverage" do\n    EFS.Oracle.check_method_coverage(__MODULE__, "{group}")\n  end\n\n'}[lang]
        lines = ""
        for g, name, _, _, _, samples in cases():
            if g != group:
                continue
            for suffix, args, output, _ in samples:
                setup, call = invocation(g, name, args, lang)
                key = f"{group}_{name}" + (f".{suffix}" if suffix else "")
                test = name + (f"_{suffix}" if suffix else "")
                lines += {"py": f"    def test_{test}(self):\n",
                          "rb": f"  def test_{test}\n",
                          "exs": f'  test "{test}" do\n'}[lang]
                comparisons = [(key, call)]
                if output == "text":
                    setup.append(f"result = {call}")
                    comparisons = [(key, "result"), (key + ".text", readable(group, lang))]
                for reference, expr in comparisons:
                    setup.append({"py": f'self.compare("{reference}", {expr})',
                                  "rb": f'compare "{reference}", {expr}',
                                  "exs": f'EFS.Oracle.compare("{reference}", {expr})'}[lang])
                lines += textwrap.indent("\n".join(setup), indent * 2) + "\n"
                lines += "\n" if lang == "py" else "  end\n\n"
        if group=="datetime":
            anchor = {"py":"    def test_today(self):","rb":"  def test_today\n","exs":'  test "today" do'}[lang]
            insert(folder/f"test_datetime.{lang}",anchor,lines,"dates",indent)
        else:
            body += lines.rstrip() + ("\n\n\n" if lang=="py" else "\nend\n\n")
    if lang == "py":
        body += "if __name__ == \"__main__\":\n    import unittest\n    unittest.main()\n"
    path.write_text(body.rstrip() + "\n")

if __name__ == "__main__":
    output = subprocess.check_output([PROBE, "time"],text=True)
    values = {k:json.loads(v) for k,v in (line.split("\t",1) for line in output.splitlines())}
    catalog = []
    programs = {lang: {} for lang in FOLDERS}
    used = set()
    for group, name, fields, n, doc, samples in cases():
        for suffix, args, field, _ in samples:
            key = group + "_" + name + ("." + suffix if suffix else "")
            if key in used:
                raise ValueError(f"Duplicate sample {key}")
            used.add(key)
            if field == "text":
                used.add(key + ".text")
        stem = {"datetime": "datetime", "timescale": "time_scale"}[group]
        for lang in FOLDERS:
            section = example(lang, group, name, fields, n, doc, samples, values)
            programs[lang].setdefault(stem, []).append(section)
        catalog.append(f"EFS_TIME({group}, {name}, {n}, {len(fields)})")
    if values.keys() != used:
        raise ValueError(f"Unmatched native samples {values.keys() ^ used}")
    manifest = ROOT/"bindings/EFSTimeScaleMethods.inc"
    license_text = (ROOT/"EFSDateTime.hpp").read_text().splitlines()[:28]
    manifest.write_text("\n".join(license_text).replace("EFSDateTime.hpp",manifest.name)
        .replace("12/17/2026 (10/25/2018) (2/13/1999)","12/21/2026") + "\n\n" + "\n".join(catalog) + "\n")
    wrappers()
    for lang in FOLDERS:
        write_examples(lang, programs[lang])
        tests(lang)
