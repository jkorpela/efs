#[[
/******************************************************************************
*
* Copyright (c) 1999-2026 EcoFinSys LLC
*
* File    : CMakeLists.txt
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

cmake_minimum_required(VERSION 3.20)
project(efs DESCRIPTION "EFS civil dates, intervals and time scales" LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR AND NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(GNUInstallDirs)
include(CTest)
find_package(Threads REQUIRED)

add_library(efs SHARED
    EFSDateTime.cpp EFSDateTimeCalc.cpp EFSTimeScale.cpp EFSTerm.cpp EFSError.cpp)
add_library(efs::efs ALIAS efs)
target_compile_features(efs PUBLIC cxx_std_23)
set_target_properties(efs PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
target_include_directories(efs PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(efs PRIVATE Threads::Threads)

option(EFS_ENABLE_TIMESTAMP_CHECKS "Validate packed timestamp inputs in date calculations" ON)
# Inline functions must see the same setting as the compiled library. Supply it
# through both exported targets and the installed headers for non-CMake clients.
set(efs_checks "$<BOOL:${EFS_ENABLE_TIMESTAMP_CHECKS}>")
target_compile_definitions(efs PUBLIC EFS_ENABLE_TIMESTAMP_CHECKS=${efs_checks})
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/EFSBuildConfig.hpp" CONTENT
"#pragma once
#if defined(EFS_ENABLE_TIMESTAMP_CHECKS) && EFS_ENABLE_TIMESTAMP_CHECKS != ${efs_checks}
#error EFS_ENABLE_TIMESTAMP_CHECKS conflicts with this EFS build
#endif
#ifndef EFS_ENABLE_TIMESTAMP_CHECKS
#define EFS_ENABLE_TIMESTAMP_CHECKS ${efs_checks}
#endif
")

option(EFS_ENABLE_IPO "Enable interprocedural optimization for Release builds" OFF)
if(EFS_ENABLE_IPO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT efs_ipo_supported OUTPUT efs_ipo_error LANGUAGES CXX)
    if(NOT efs_ipo_supported)
        message(FATAL_ERROR "IPO is unavailable: ${efs_ipo_error}")
    endif()
    set_property(TARGET efs PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        # Let GCC inline internal calls across source files in the shared library.
        target_compile_options(efs PRIVATE $<$<CONFIG:Release>:-fno-semantic-interposition>)
    endif()
endif()

# Reuse the same object files. Linking the archive lets a C++ client
# inline small arithmetic operations across the library boundary with IPO.
option(EFS_BUILD_STATIC "Also build the static C++ library" ${EFS_ENABLE_IPO})
if(EFS_BUILD_STATIC)
    add_library(efs_static STATIC $<TARGET_OBJECTS:efs>)
    add_library(efs::efs_static ALIAS efs_static)
    set_target_properties(efs_static PROPERTIES OUTPUT_NAME efs LINKER_LANGUAGE CXX)
    target_compile_features(efs_static INTERFACE cxx_std_23)
    target_compile_definitions(efs_static INTERFACE EFS_ENABLE_TIMESTAMP_CHECKS=${efs_checks})
    target_include_directories(efs_static INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
    target_link_libraries(efs_static PUBLIC ${CMAKE_THREAD_LIBS_INIT})
    if(EFS_ENABLE_IPO)
        set_property(TARGET efs_static PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_compile_options(efs_static INTERFACE $<$<CONFIG:Release>:-flto=auto>)
            target_link_options(efs_static INTERFACE $<$<CONFIG:Release>:-flto=auto>)
        endif()
    endif()
    install(TARGETS efs_static EXPORT efsTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
endif()

option(EFS_TEST_WITH_ERFA "Check time conversions against ERFA" OFF)
if(EFS_TEST_WITH_ERFA AND BUILD_TESTING)
    find_library(EFS_ERFA_REFERENCE NAMES erfa liberfa.so.1 REQUIRED)
endif()

if(BUILD_TESTING)
    add_executable(efs_time_scales tests/EFSTimeScaleTests.cpp)
    target_link_libraries(efs_time_scales PRIVATE efs::efs)
    set_target_properties(efs_time_scales PROPERTIES CXX_EXTENSIONS NO)
    add_test(NAME efs_time_scales COMMAND efs_time_scales)

    if(EFS_TEST_WITH_ERFA)
        add_executable(efs_time_reference tests/EFSTimeScaleReference.cpp)
        target_link_libraries(efs_time_reference PRIVATE efs::efs "${EFS_ERFA_REFERENCE}")
        set_target_properties(efs_time_reference PROPERTIES CXX_EXTENSIONS NO)
        add_test(NAME efs_time_reference COMMAND efs_time_reference)
    endif()

    add_executable(efs_tests tests/EFSTests.cpp)
    target_link_libraries(efs_tests PRIVATE efs::efs Threads::Threads)
    set_target_properties(efs_tests PROPERTIES CXX_EXTENSIONS NO)
    add_test(NAME efs_tests COMMAND efs_tests)
    if(TARGET efs_static)
        add_executable(efs_static_tests tests/EFSTests.cpp)
        target_link_libraries(efs_static_tests PRIVATE efs::efs_static Threads::Threads)
        set_target_properties(efs_static_tests PROPERTIES CXX_EXTENSIONS NO)
        add_test(NAME efs_static_tests COMMAND efs_static_tests)
    endif()

endif()

option(EFS_BUILD_RUBY "Build the native Ruby 4 extension" OFF)
option(EFS_BUILD_PYTHON "Build the native Python extension" OFF)
option(EFS_BUILD_ELIXIR "Build the native Elixir extension" OFF)

if(BUILD_TESTING AND (EFS_BUILD_RUBY OR EFS_BUILD_PYTHON OR EFS_BUILD_ELIXIR))
    add_executable(efs_reference tests/EFSBindingReference.cpp)
    target_link_libraries(efs_reference PRIVATE efs::efs)
    set_target_properties(efs_reference PROPERTIES CXX_EXTENSIONS NO)
endif()

if(EFS_BUILD_RUBY)
    add_subdirectory(ruby)
endif()
if(EFS_BUILD_PYTHON)
    add_subdirectory(python)
endif()
if(EFS_BUILD_ELIXIR)
    add_subdirectory(elixir)
endif()

# The language modules and their test program must use the same libefs.
# Linux searches DT_RPATH before LD_LIBRARY_PATH, unlike DT_RUNPATH.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    foreach(binding IN ITEMS efs_python efs_elixir efs_reference)
        if(TARGET ${binding})
            set_target_properties(${binding} PROPERTIES BUILD_RPATH_USE_ORIGIN ON)
            target_link_options(${binding} PRIVATE "LINKER:--disable-new-dtags")
        endif()
    endforeach()
endif()

install(FILES LICENSE LICENSE.ERFA DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/efs)
install(TARGETS efs EXPORT efsTargets LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
set(efs_public_headers EFSDateTime.hpp EFSDateTimeCalc.hpp EFSTimeScale.hpp EFSTerm.hpp EFSError.hpp)
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR OR BUILD_TESTING)
    # One independently runnable program per public header.
    set(example_headers ${efs_public_headers})
    add_custom_target(efs_examples)
    set(example_runner "#!/usr/bin/tcsh -ef\n")
    foreach(header IN LISTS example_headers)
        get_filename_component(name "${header}" NAME_WE)
        set(program "doc/examples/${name}Example.cpp")
        set(target "efs_example_${name}")
        add_executable(${target} "${program}")
        set_target_properties(${target} PROPERTIES CXX_EXTENSIONS NO OUTPUT_NAME "${name}"
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/examples")
        target_link_libraries(${target} PRIVATE efs::efs)
        add_dependencies(efs_examples ${target})
        list(APPEND example_sources "${program}")
        if(BUILD_TESTING)
            add_test(NAME ${target} COMMAND ${target})
            set_tests_properties(${target} PROPERTIES LABELS examples)
        endif()
        string(APPEND example_runner "echo '== ${name} =='\n\"$<TARGET_FILE:${target}>\"")
        string(APPEND example_runner "\n")
    endforeach()
    # Keep the original run-all entry point and its optional Earth orientation file.
    add_custom_target(efs_example DEPENDS efs_examples)
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/efs_example"
        CONTENT "${example_runner}echo 'All examples passed.'\n"
        FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
endif()

install(FILES ${efs_public_headers} "${CMAKE_CURRENT_BINARY_DIR}/EFSBuildConfig.hpp"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT efsTargets FILE efs-config.cmake NAMESPACE efs::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/efs)

# Documentation is opt-in. Consumers can build and install EFS without Doxygen or TeX.
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    find_package(Doxygen QUIET COMPONENTS doxygen)
    if(Doxygen_FOUND)
        set(DOXYGEN_PROJECT_NAME "EFS")
        set(DOXYGEN_PROJECT_BRIEF "C++23 civil dates, nanosecond timestamps and time scales")
        set(DOXYGEN_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/docs")
        set(DOXYGEN_USE_MDFILE_AS_MAINPAGE "doc/guide.md")
        # Keep the Markdown license comment out of the rendered guide.
        set(DOXYGEN_FILTER_PATTERNS "*guide.md=sed '1,/^-->/d'")
        get_target_property(efs_sources efs SOURCES)
        set(DOXYGEN_EXTRACT_ALL YES)
        set(DOXYGEN_EXTRACT_PRIVATE YES)
        set(DOXYGEN_EXTRACT_STATIC YES)
        set(DOXYGEN_JAVADOC_AUTOBRIEF YES)
        set(DOXYGEN_GENERATE_HTML YES)
        set(DOXYGEN_SOURCE_BROWSER YES)
        set(DOXYGEN_STRIP_CODE_COMMENTS NO)
        set(DOXYGEN_REFERENCED_BY_RELATION YES)
        set(DOXYGEN_REFERENCES_RELATION YES)
        set(DOXYGEN_GENERATE_TREEVIEW YES)
        set(DOXYGEN_ENUM_VALUES_PER_LINE 2)
        set(DOXYGEN_GENERATE_LATEX YES)
        set(DOXYGEN_COMPACT_LATEX YES)
        set(DOXYGEN_PAPER_TYPE letter)
        set(DOXYGEN_LATEX_BATCHMODE YES)
        set(DOXYGEN_LATEX_EXTRA_STYLESHEET "${CMAKE_CURRENT_SOURCE_DIR}/doc/EFSReference.sty")
        set(DOXYGEN_QUIET YES)
        set(DOXYGEN_WARN_AS_ERROR YES)
        doxygen_add_docs(docs doc/guide.md ${example_sources}
            ${efs_public_headers} EFSDateParsing.hpp ${efs_sources}
            COMMENT "Generating the EFS library documentation and HTML source browser")

        add_custom_command(TARGET docs POST_BUILD
            COMMAND "${CMAKE_COMMAND}" "-Dhtml=${DOXYGEN_OUTPUT_DIRECTORY}/html"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/doc/FixIndexLinks.cmake"
            VERBATIM)

        find_program(EFS_DOCS_MAKE make)
        find_program(EFS_DOCS_PDFLATEX pdflatex)
        find_program(EFS_DOCS_MAKEINDEX makeindex)
        if(EFS_DOCS_MAKE AND EFS_DOCS_PDFLATEX AND EFS_DOCS_MAKEINDEX)
            add_custom_target(docs-pdf
                COMMAND "${EFS_DOCS_MAKE}" -C "${DOXYGEN_OUTPUT_DIRECTORY}/latex"
                DEPENDS docs
                COMMENT "Typesetting the EFS API reference"
                VERBATIM)
        endif()
    endif()
endif()
