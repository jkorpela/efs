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

find_program(ELIXIR_EXECUTABLE elixir REQUIRED)
find_program(ELIXIRC_EXECUTABLE elixirc REQUIRED)
find_program(ERL_EXECUTABLE erl REQUIRED)
execute_process(COMMAND "${ERL_EXECUTABLE}" +S 2:2 -noshell -eval
    "io:format(\"~s\", [code:root_dir()]), halt()."
    OUTPUT_VARIABLE erl_root COMMAND_ERROR_IS_FATAL ANY)
find_path(ERL_INCLUDE_DIR erl_nif.h HINTS "${erl_root}/usr/include" REQUIRED)
add_library(efs_elixir MODULE EFSElixir.cpp)
target_link_libraries(efs_elixir PRIVATE efs::efs)
target_include_directories(efs_elixir SYSTEM PRIVATE "${ERL_INCLUDE_DIR}")
target_include_directories(efs_elixir PRIVATE "${PROJECT_SOURCE_DIR}/bindings")
set(ebin "${CMAKE_CURRENT_BINARY_DIR}/ebin")
set_target_properties(efs_elixir PROPERTIES CXX_EXTENSIONS NO PREFIX "" OUTPUT_NAME efs_nif
    LIBRARY_OUTPUT_DIRECTORY "${ebin}" INSTALL_RPATH "$ORIGIN/../../..")

set(beam_env "${CMAKE_COMMAND}" -E env "ERL_FLAGS=+S 4:4")
set(modules EFS EFS.Native EFS.DateTime EFS.DateTime.Gregorian EFS.Term EFS.Error EFS.DateTime.TimeScale)
set(beams)
foreach(mod IN LISTS modules)
    list(APPEND beams "${ebin}/Elixir.${mod}.beam")
endforeach()
add_custom_command(OUTPUT ${beams}
    COMMAND ${beam_env} "${ELIXIRC_EXECUTABLE}" --warnings-as-errors --ignore-module-conflict -pa "${ebin}"
        -o "${ebin}" "${CMAKE_CURRENT_SOURCE_DIR}/lib/efs.ex"
    DEPENDS efs_elixir "${CMAKE_CURRENT_SOURCE_DIR}/lib/efs.ex" "${PROJECT_SOURCE_DIR}/bindings/EFSMethods.inc"
            "${PROJECT_SOURCE_DIR}/bindings/EFSTimeScaleMethods.inc"
    VERBATIM)
add_custom_target(efs_elixir_modules ALL DEPENDS ${beams})
set(elixir_site "${CMAKE_INSTALL_LIBDIR}/efs/elixir/ebin")
install(TARGETS efs_elixir LIBRARY DESTINATION "${elixir_site}")
install(FILES ${beams} DESTINATION "${elixir_site}")

find_program(EFS_DOCS_PYTHON python3)
if(EFS_DOCS_PYTHON)
    add_custom_target(elixir_docs
        COMMAND ${beam_env} "${ELIXIR_EXECUTABLE}" -pa "${ebin}"
            "${CMAKE_CURRENT_SOURCE_DIR}/build_docs.exs" "${CMAKE_CURRENT_BINARY_DIR}/api.json"
        COMMAND "${EFS_DOCS_PYTHON}" "${PROJECT_SOURCE_DIR}/bindings/build_docs.py"
            elixir "${CMAKE_CURRENT_BINARY_DIR}/docs" "${CMAKE_CURRENT_BINARY_DIR}/api.json"
        DEPENDS efs_elixir_modules VERBATIM)
endif()
if(BUILD_TESTING)
    foreach(suite IN ITEMS time_scale time_edges datetime error term examples)
        add_test(NAME efs_elixir_${suite} COMMAND ${beam_env}
            "EFS_REFERENCE=$<TARGET_FILE:efs_reference>" "${ELIXIR_EXECUTABLE}" -pa "${ebin}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test/test_${suite}.exs")
    endforeach()
endif()
