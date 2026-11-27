cmake_minimum_required(VERSION 3.20)
project(embedded_c_cpp_mastery LANGUAGES CXX)

# ----------------------------------------------------------------------------
# Embedded-style build: no exceptions, no RTTI, warnings are errors.
# Every example builds and runs on your PC (host) so you can learn without a
# board. See cmake/arm-none-eabi.cmake for cross-compiling to a Cortex-M.
# ----------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(
  -Wall -Wextra -Wpedantic -Wshadow
  -Wconversion -Wsign-conversion
  -Werror
  -fno-exceptions -fno-rtti
)

find_package(Threads REQUIRED)
enable_testing()

# One executable (and one CTest test) per reference file in NN_module/src/**.cpp
file(GLOB_RECURSE EXAMPLE_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_SOURCE_DIR}/[0-9][0-9]_*/src/*.cpp)

foreach(src ${EXAMPLE_SOURCES})
  file(RELATIVE_PATH rel ${CMAKE_SOURCE_DIR} ${src})
  string(REPLACE "/src/" "/" rel ${rel})
  string(REPLACE ".cpp" "" rel ${rel})
  string(REPLACE "/" "__" target ${rel})
  add_executable(${target} ${src})
  target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/common/include)
  target_link_libraries(${target} PRIVATE Threads::Threads)
  add_test(NAME ${target} COMMAND ${target})
endforeach()

# ----------------------------------------------------------------------------
# Worksheets: your practice copies (NN_module/worksheet/**.cpp) with TODOs.
# Off by default because unfinished worksheets don't compile cleanly.
#   cmake -B build -DBUILD_WORKSHEETS=ON
#   cmake --build build -- -k       # -k: keep going past unfinished files
#   ctest --test-dir build -R worksheet
# ----------------------------------------------------------------------------
option(BUILD_WORKSHEETS "Build the practice worksheets" OFF)
if(BUILD_WORKSHEETS)
  file(GLOB_RECURSE WORKSHEET_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/[0-9][0-9]_*/worksheet/*.cpp)
  foreach(src ${WORKSHEET_SOURCES})
    file(RELATIVE_PATH rel ${CMAKE_SOURCE_DIR} ${src})
    string(REPLACE "/worksheet/" "/" rel ${rel})
    string(REPLACE ".cpp" "" rel ${rel})
    string(REPLACE "/" "__" target ${rel})
    set(target "worksheet__${target}")
    add_executable(${target} ${src})
    # Unfinished code produces warnings (unused params, missing return): don't fail on them.
    target_compile_options(${target} PRIVATE -Wno-error)
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/common/include)
    target_link_libraries(${target} PRIVATE Threads::Threads)
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES TIMEOUT 20)
  endforeach()
endif()
