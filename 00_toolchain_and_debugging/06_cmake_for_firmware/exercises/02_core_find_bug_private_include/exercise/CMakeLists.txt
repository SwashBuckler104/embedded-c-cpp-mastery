# Exercise 02 - core (15 min) - Find the bug: the library its own users can't compile against
#
# The sources in ../project are an "imu" library and an application that uses it. The library
# builds. The application fails with "imu/imu.h: No such file or directory". When someone
# "fixes" that by adding the include path to the application as well, it fails again with
# #error "IMU_RATE_HZ must be defined...".
#
# TASK
#   Fix this CMakeLists.txt so that linking against imu is all the application needs:
#   nothing about imu should be repeated on imu_app.
#
# BUILD AND RUN (from this exercise's folder)
#   cmake -S exercise -B build/exercise && cmake --build build/exercise && ./build/exercise/imu_app
#
#   Done when it builds and prints: accel_z=981 mg period=2500 us
#   Then compare with solution/CMakeLists.txt. Hints are at the bottom of this file.

cmake_minimum_required(VERSION 3.16)
project(imu_app LANGUAGES C)

set(P ${CMAKE_CURRENT_SOURCE_DIR}/../project)

add_library(imu STATIC ${P}/src/imu.c)
target_include_directories(imu PRIVATE ${P}/include)
target_compile_definitions(imu PRIVATE IMU_RATE_HZ=400)

add_executable(imu_app ${P}/app/main.c)
target_link_libraries(imu_app PRIVATE imu)

# HINTS (read one at a time)
#
# 1. target_link_libraries(app PRIVATE lib) gives app the library's "usage requirements": its
#    PUBLIC and INTERFACE properties. Its PRIVATE properties stay with the library.
#
# 2. Who includes imu/imu.h? Both imu.c and main.c. And who uses IMU_RATE_HZ? The header,
#    so every file that includes it.
#
# 3. Make both PUBLIC. Use INTERFACE for settings only users need (header-only libraries),
#    and PRIVATE for settings only the library's own .c files need (warnings, internal macros).
