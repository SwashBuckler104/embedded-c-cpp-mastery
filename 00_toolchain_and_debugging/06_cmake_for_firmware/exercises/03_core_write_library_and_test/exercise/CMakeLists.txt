# Exercise 03 - core (20-30 min) - Write a CMakeLists.txt: library, application and test
#
# The sources in ../project are a fixed-point low-pass filter library, a demo application and
# a test program.
#
# TASK
#   Complete this CMakeLists.txt in modern, target-based CMake:
#   1. a static library "filter" from src/filter.c. Its users must get include/ automatically.
#   2. an executable "filter_demo" from app/main.c, linked to filter.
#   3. testing enabled, and an executable "filter_test" from tests/test_filter.c, registered
#      with CTest as a test called "filter_test" with the label "unit".
#
# RULES
#   - No include_directories(), link_libraries() or CMAKE_C_FLAGS edits: everything goes on
#     targets.
#   - Don't list header files or use file(GLOB): name the sources.
#
# BUILD AND RUN (from this exercise's folder)
#   cmake -S exercise -B build/exercise && cmake --build build/exercise
#   ctest --test-dir build/exercise -L unit --output-on-failure    # exactly one test, passing
#   ./build/exercise/filter_demo
#
#   Then compare with solution/CMakeLists.txt. Hints are at the bottom of this file.

cmake_minimum_required(VERSION 3.16)
project(filter_project LANGUAGES C)

set(P ${CMAKE_CURRENT_SOURCE_DIR}/../project)

# TODO:
#  1. a static library "filter" from ${P}/src/filter.c, whose users get ${P}/include
#  2. an executable "filter_demo" from ${P}/app/main.c, linked to filter
#  3. testing enabled, an executable "filter_test" from ${P}/tests/test_filter.c,
#     registered as a CTest test named "filter_test" with the label "unit"

# HINTS (read one at a time)
#
# 1. add_library(filter STATIC ...) and target_include_directories(filter PUBLIC ...).
#
# 2. enable_testing() must come before add_test() in the top-level CMakeLists.txt, or ctest
#    finds nothing.
#
# 3. Labels are a test property: set_tests_properties(filter_test PROPERTIES LABELS unit).
