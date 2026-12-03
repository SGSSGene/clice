# SPDX-FileCopyrightText: 2023 Gottlieb+Freitag <info@gottliebtfreitag.de>
# SPDX-License-Identifier: CC0-1.0
cmake_minimum_required (VERSION 3.25)

project(clice LANGUAGES CXX
            DESCRIPTION "clice -- command line interface argument parsing")

# check if this is the main project
if (${PROJECT_IS_TOP_LEVEL})
    if (WIN32)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /bigobj /EHsc")
    elseif (APPLE)
    else ()
#!TODO Some clang bug breaks this
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Werror -pedantic")
    endif ()
endif ()

include(cmake/CPM.cmake)
CPMAddPackage("gh:SGSSGene/cpmpack@1.1.4")
loadCPMPack("${CMAKE_CURRENT_SOURCE_DIR}/cpmpack.json")
enable_testing()

# Catch2 only exists when the tests are built (not when clice is used by another project)
if (CLICE_BUILD_TEST AND TARGET Catch2)
    target_compile_features(Catch2 PRIVATE cxx_std_20)
endif ()

# the bash/zsh completion scripts detect the shell via /proc/<pid>/exe, which only exists on linux
if (CLICE_BUILD_TEST AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_program(CLICE_BASH_PROGRAM bash)
    if (CLICE_BASH_PROGRAM)
        add_test(NAME test_clice_bash_completion
                 COMMAND ${CLICE_BASH_PROGRAM} ${CMAKE_CURRENT_SOURCE_DIR}/src/test_clice_completion/test_bash_completion.sh
                         $<TARGET_FILE:test_clice_completion>)
    endif ()
    find_program(CLICE_ZSH_PROGRAM zsh)
    if (CLICE_ZSH_PROGRAM)
        add_test(NAME test_clice_zsh_completion
                 COMMAND ${CLICE_ZSH_PROGRAM} -f ${CMAKE_CURRENT_SOURCE_DIR}/src/test_clice_completion/test_zsh_completion.zsh
                         $<TARGET_FILE:test_clice_completion>)
    endif ()
endif ()

if (CLICE_USE_TDL)
    target_link_libraries(clice INTERFACE tdl::tdl)
    target_compile_definitions(clice INTERFACE CLICE_USE_TDL)
endif ()
