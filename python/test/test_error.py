# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : test_error.py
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

import unittest
from oracle import OracleTest, efs

D = efs.DateTime
T = efs.Term

class TestError(OracleTest):
    scope = efs.Error

    def test_method_coverage(self):
        self.check_method_coverage()

    def test_new(self):
        self.compare("error.default", str(efs.Error.new()))
        self.compare("error.specific", str(efs.Error.new("Missing trade date")))

    def test_why(self):
        self.compare("error.default", efs.Error.new().why())
        self.compare("error.embedded", efs.Error.new("a\0b").why())

    def test_to_s(self):
        self.compare("error.specific", efs.Error.new("Missing trade date").to_s())

    def test_from_stream(self):
        self.compare("error.stream_message", efs.Error.from_stream("Invalid row 7").why())
        with self.assertRaises(TypeError):
            efs.Error.from_stream(None)

    def test_to_char(self):
        self.compare("error.stream", efs.Error.from_stream("Invalid row 7").to_char())
        self.compare("error.c_string", efs.Error.new("a\0b").to_char())

    def test_native_exceptions(self):
        self.compare("badDate", str(self.rejection(lambda: D.date(20240230))))
        self.compare("badTerm", str(self.rejection(lambda: T.new("3M"))))

if __name__ == "__main__":
    unittest.main()
