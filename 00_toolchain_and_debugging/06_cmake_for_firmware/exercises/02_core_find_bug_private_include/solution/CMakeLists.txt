# Solution 02 - the library its own users can't compile against
#
# BUILD AND RUN (from this exercise's folder)
#   cmake -S solution -B build/solution && cmake --build build/solution && ./build/solution/imu_app
#
# Expected output: accel_z=981 mg period=2500 us

cmake_minimum_required(VERSION 3.16)
project(imu_app LANGUAGES C)

set(P ${CMAKE_CURRENT_SOURCE_DIR}/../project)

add_library(imu STATIC ${P}/src/imu.c)
# Bug was: both were PRIVATE, so they applied only to imu.c. Anything a user
# of the library needs to compile against its header (include path, macros
# the header relies on) must be PUBLIC (or INTERFACE if only users need it).
target_include_directories(imu PUBLIC ${P}/include)
target_compile_definitions(imu PUBLIC IMU_RATE_HZ=400)

add_executable(imu_app ${P}/app/main.c)
target_link_libraries(imu_app PRIVATE imu)
