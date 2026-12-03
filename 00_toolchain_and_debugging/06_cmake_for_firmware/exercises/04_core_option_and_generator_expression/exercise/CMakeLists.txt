# Exercise 04 - core (20-25 min) - Build options and generator expressions
#
# Firmware builds come in variants: logging compiled in or out, verbose diagnostics only in
# debug builds.
#
# TASK
#   - Add option(LOG_ENABLED ...), default ON. It builds the log library from log_uart.c when
#     ON and from log_null.c when OFF.
#   - Define LOG_VERBOSE=1 for the Debug configuration only, using a generator expression
#     (not an if(CMAKE_BUILD_TYPE ...)).
#
# BUILD AND RUN (from this exercise's folder): three variants, each with its expected output
#   cmake -S exercise -B build/dbg -DCMAKE_BUILD_TYPE=Debug && cmake --build build/dbg && ./build/dbg/log_demo
#       log: uart verbose
#   cmake -S exercise -B build/rel -DCMAKE_BUILD_TYPE=Release && cmake --build build/rel && ./build/rel/log_demo
#       log: uart quiet
#   cmake -S exercise -B build/off -DCMAKE_BUILD_TYPE=Debug -DLOG_ENABLED=OFF && cmake --build build/off && ./build/off/log_demo
#       log: null
#
#   Then compare with solution/CMakeLists.txt. Hints are at the bottom of this file.

cmake_minimum_required(VERSION 3.16)
project(logging LANGUAGES C)

set(P ${CMAKE_CURRENT_SOURCE_DIR}/../project)

# TODO: an option LOG_ENABLED (default ON) that selects log_uart.c (ON) or
# log_null.c (OFF), and LOG_VERBOSE=1 defined for the Debug configuration only.
add_library(log STATIC ${P}/src/log_uart.c)
target_include_directories(log PUBLIC ${P}/include)

add_executable(log_demo ${P}/app/main.c)
target_link_libraries(log_demo PRIVATE log)

# HINTS (read one at a time)
#
# 1. option(NAME "description" ON) creates a cached boolean, and if(NAME) reads it at
#    configure time.
#
# 2. $<$<CONFIG:Debug>:LOG_VERBOSE=1> expands to LOG_VERBOSE=1 in Debug and to nothing
#    otherwise.
#
# 3. Why not if(CMAKE_BUILD_TYPE STREQUAL Debug)? With multi-config generators (Visual
#    Studio, Xcode, Ninja Multi-Config) the configuration is chosen at build time, and
#    CMAKE_BUILD_TYPE is empty.
