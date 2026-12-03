# Solution 03 - library, application and test
#
# BUILD AND RUN (from this exercise's folder)
#   cmake -S solution -B build/solution && cmake --build build/solution
#   ctest --test-dir build/solution -L unit --output-on-failure
#   ./build/solution/filter_demo

cmake_minimum_required(VERSION 3.16)
project(filter_project LANGUAGES C)

set(P ${CMAKE_CURRENT_SOURCE_DIR}/../project)

add_library(filter STATIC ${P}/src/filter.c)
target_include_directories(filter PUBLIC ${P}/include)

add_executable(filter_demo ${P}/app/main.c)
target_link_libraries(filter_demo PRIVATE filter)

enable_testing()
add_executable(filter_test ${P}/tests/test_filter.c)
target_link_libraries(filter_test PRIVATE filter)
add_test(NAME filter_test COMMAND filter_test)
set_tests_properties(filter_test PROPERTIES LABELS unit)
