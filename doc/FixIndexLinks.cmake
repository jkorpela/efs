#[[
/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : FixIndexLinks.cmake
* Date    : 12/17/2026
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
]]

# Doxygen 1.18 generates a letter bar even on short lists without letter
# headings. It also encodes punctuation in heading IDs but not in their links.
file(GLOB indexes "${html}/functions*.html" "${html}/globals*.html" "${html}/namespacemembers*.html")
foreach(index IN LISTS indexes)
    file(READ "${index}" original)
    set(page "${original}")
    if(NOT page MATCHES "id=\"index_")
        string(REGEX REPLACE "<div class=\"qindex\">[^\n]*</div>" "" page "${page}")
    else()
        if(page MATCHES "id=\"index__5F\"")
            string(REPLACE "href=\"#index__\"" "href=\"#index__5F\"" page "${page}")
        endif()
        if(page MATCHES "id=\"index__7E\"")
            string(REPLACE "href=\"#index_~\"" "href=\"#index__7E\"" page "${page}")
        endif()
    endif()
    if(NOT page STREQUAL original)
        file(WRITE "${index}" "${page}")
    endif()
endforeach()
