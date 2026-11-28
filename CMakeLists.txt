cmake_minimum_required(VERSION 3.21)
project(embedded_c_cpp_course LANGUAGES C CXX)

# -----------------------------------------------------------------------------
# Embedded C/C++ course. Every example and exercise builds on the host with
# strict, embedded-style flags (see cmake/EmbCourse.cmake):
#   C  : -std=c17   -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror
#   C++: -std=c++20 (same warnings) -fno-exceptions -fno-rtti
# Use the presets in CMakePresets.json (see README).
# -----------------------------------------------------------------------------

set(EMB_SANITIZER "" CACHE STRING "Sanitizer build: empty, asan-ubsan or tsan")
set_property(CACHE EMB_SANITIZER PROPERTY STRINGS "" asan-ubsan tsan)
message(STATUS "EMB_SANITIZER: '${EMB_SANITIZER}' (C compiler: ${CMAKE_C_COMPILER})")
# Sanitizer presets run tests under `setarch -R` (ASLR off for the test
# process). Linux 6.x kernels default to high mmap randomisation
# (vm.mmap_rnd_bits=32), which makes ThreadSanitizer abort with "unexpected
# memory mapping" and makes ASan from LLVM < 18 crash intermittently at start-up.
# Disabling ASLR for the test process avoids both without needing root.
set(EMB_TEST_LAUNCHER "" CACHE STRING "Command prefix for running tests")
set(EMB_TEST_TIMEOUT 60 CACHE STRING "Per-test timeout in seconds")
option(EMB_WITH_FREERTOS "Fetch FreeRTOS (POSIX port) and build the RTOS lessons" OFF)

include(cmake/EmbCourse.cmake)

if(CMAKE_CROSSCOMPILING)
  # Cross builds only contain the bare-metal targets (startup code, linker
  # scripts). Host tests need an OS to run.
  file(GLOB arm_dirs LIST_DIRECTORIES true
       ${PROJECT_SOURCE_DIR}/[0-9][0-9]_*/[0-9][0-9]_*/arm)
  foreach(d ${arm_dirs})
    if(EXISTS ${d}/CMakeLists.txt)
      file(RELATIVE_PATH rel ${PROJECT_SOURCE_DIR} ${d})
      add_subdirectory(${d} ${CMAKE_BINARY_DIR}/${rel})
    endif()
  endforeach()
  return()
endif()

enable_testing()
find_package(Threads REQUIRED)

add_library(emb_test STATIC common/test/emb_test_main.c)
emb_apply_settings(emb_test)
target_include_directories(emb_test PUBLIC common/test)

if(EMB_WITH_FREERTOS)
  include(cmake/FreeRTOS.cmake)
endif()

emb_add_all_modules()
