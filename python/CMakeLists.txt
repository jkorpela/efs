# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : CMakeLists.txt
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

# Match the interpreter invoked by "python3", including local installations.
find_program(Python3_EXECUTABLE NAMES python3 REQUIRED)
execute_process(COMMAND "${Python3_EXECUTABLE}" -c
    "import sys,sysconfig as s\nif sys.version_info < (3,10): sys.exit('EFS requires Python 3.10 or newer')\nprint(';'.join([s.get_path('include'),s.get_path('platinclude'),s.get_config_var('EXT_SUFFIX'),s.get_python_version()]))"
    OUTPUT_VARIABLE config OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
list(GET config 0 headers)
list(GET config 1 platform_headers)
list(GET config 2 suffix)
list(GET config 3 version)
if(NOT EXISTS "${headers}/Python.h")
    message(FATAL_ERROR "Install development headers for ${Python3_EXECUTABLE}")
endif()
add_library(efs_python MODULE EFSPython.cpp)
target_include_directories(efs_python SYSTEM PRIVATE "${headers}" "${platform_headers}")
target_link_libraries(efs_python PRIVATE efs::efs)
target_include_directories(efs_python PRIVATE "${PROJECT_SOURCE_DIR}/bindings")
set_target_properties(efs_python PROPERTIES CXX_EXTENSIONS NO PREFIX "" OUTPUT_NAME _efs SUFFIX "${suffix}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/efs" INSTALL_RPATH "$ORIGIN/../../..")
configure_file(efs/__init__.py efs/__init__.py COPYONLY)

set(efs_python_site "${CMAKE_INSTALL_LIBDIR}/python${version}/site-packages/efs")
install(TARGETS efs_python LIBRARY DESTINATION "${efs_python_site}")
install(FILES efs/__init__.py DESTINATION "${efs_python_site}")

add_custom_target(python_docs
    COMMAND "${CMAKE_COMMAND}" -E env "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}"
        "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/bindings/build_docs.py"
        python "${CMAKE_CURRENT_BINARY_DIR}/docs"
    DEPENDS efs_python VERBATIM)

if(BUILD_TESTING)
    foreach(suite IN ITEMS time_scale time_edges datetime error term examples)
        add_test(NAME efs_python_${suite} COMMAND "${CMAKE_COMMAND}" -E env
            "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}" "EFS_REFERENCE=$<TARGET_FILE:efs_reference>"
            "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test/test_${suite}.py")
    endforeach()
endif()
