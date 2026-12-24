# /******************************************************************************
# *
# * Copyright (c) 1999-2026 EcoFinSys LLC
# *
# * File    : CMakeLists.txt
# * Date    : 12/17/2026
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

# Query the selected Ruby directly so headers and ABI always match the interpreter.
find_program(EFS_RUBY_EXECUTABLE NAMES ruby ruby4.0 REQUIRED)
execute_process(
    COMMAND "${EFS_RUBY_EXECUTABLE}" -rrbconfig -e
        "abort 'EFS needs Ruby 4' unless RUBY_VERSION.start_with?('4.')\nprint RbConfig::CONFIG.values_at('rubyhdrdir','rubyarchhdrdir','DLEXT','ruby_version').join(';')"
    OUTPUT_VARIABLE ruby_config
    COMMAND_ERROR_IS_FATAL ANY)
list(GET ruby_config 0 ruby_headers)
list(GET ruby_config 1 ruby_arch_headers)
list(GET ruby_config 2 ruby_extension)
list(GET ruby_config 3 ruby_abi)
if(NOT EXISTS "${ruby_headers}/ruby.h" OR NOT EXISTS "${ruby_arch_headers}/ruby/config.h")
    message(FATAL_ERROR "Install development headers for ${EFS_RUBY_EXECUTABLE}")
endif()

# The loading interpreter supplies the Ruby C API. Bind to the same EFS shared library
# as the C++ tests, both in the build tree and after a relocatable installation.
add_library(efs_ruby MODULE EFSRuby.cpp)
target_include_directories(efs_ruby SYSTEM PRIVATE "${ruby_headers}" "${ruby_arch_headers}")
target_link_libraries(efs_ruby PRIVATE efs::efs)
target_include_directories(efs_ruby PRIVATE "${PROJECT_SOURCE_DIR}/bindings")
set_target_properties(efs_ruby PROPERTIES
    CXX_EXTENSIONS NO PREFIX "" OUTPUT_NAME efs SUFFIX ".${ruby_extension}"
    INSTALL_RPATH "$ORIGIN/../..")
install(TARGETS efs_ruby LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}/ruby/${ruby_abi}")

# Keep RDoc optional for consumers that only build the extension.
add_custom_target(rdoc
    COMMAND "${EFS_RUBY_EXECUTABLE}" "-I$<TARGET_FILE_DIR:efs_ruby>"
            "${CMAKE_CURRENT_SOURCE_DIR}/build_rdoc.rb" "${CMAKE_CURRENT_BINARY_DIR}"
    DEPENDS efs_ruby
    COMMENT "Generating the EFS Ruby reference from the native API and runnable examples"
    VERBATIM)

if(BUILD_TESTING)
    foreach(suite IN ITEMS time_scale time_edges datetime error term)
        add_test(NAME efs_ruby_${suite}
            COMMAND "${EFS_RUBY_EXECUTABLE}" "-I$<TARGET_FILE_DIR:efs_ruby>"
                    "${CMAKE_CURRENT_SOURCE_DIR}/test/test_${suite}.rb" "$<TARGET_FILE:efs_reference>")
    endforeach()
    add_test(NAME efs_ruby_examples
        COMMAND "${EFS_RUBY_EXECUTABLE}" "-I$<TARGET_FILE_DIR:efs_ruby>"
                "${CMAKE_CURRENT_SOURCE_DIR}/test/examples_test.rb")
endif()
