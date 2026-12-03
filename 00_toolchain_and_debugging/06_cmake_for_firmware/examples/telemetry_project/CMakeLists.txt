# A minimal modern-CMake project: one library, one application, one test.
# Configure, build and test it on its own:
#   cmake -S . -B build && cmake --build build && ctest --test-dir build && ./build/telemetry_demo
cmake_minimum_required(VERSION 3.16)
project(telemetry_template LANGUAGES C)

# Settings that belong to the whole build go on targets, not in global flags.
add_library(telemetry STATIC src/telemetry.c)
target_include_directories(telemetry PUBLIC include)          # users need the header
target_compile_features(telemetry PUBLIC c_std_11)            # users compile as C11+ too
target_compile_options(telemetry PRIVATE -Wall -Wextra -Werror) # only this library's sources

option(TELEMETRY_CRC "Append a checksum to every frame" ON)
if(TELEMETRY_CRC)
  target_compile_definitions(telemetry PUBLIC TELEMETRY_WITH_CRC=1)
endif()

add_executable(telemetry_demo app/main.c)
target_link_libraries(telemetry_demo PRIVATE telemetry) # include dirs and defines come along

enable_testing()
add_executable(telemetry_test tests/test_telemetry.c)
target_link_libraries(telemetry_test PRIVATE telemetry)
add_test(NAME telemetry_test COMMAND telemetry_test)
set_tests_properties(telemetry_test PROPERTIES LABELS unit)
