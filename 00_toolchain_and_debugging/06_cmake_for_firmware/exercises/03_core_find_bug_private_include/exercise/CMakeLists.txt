cmake_minimum_required(VERSION 3.16)
project(imu_app LANGUAGES C)

set(P ${CMAKE_CURRENT_SOURCE_DIR}/../project)

add_library(imu STATIC ${P}/src/imu.c)
target_include_directories(imu PRIVATE ${P}/include)
target_compile_definitions(imu PRIVATE IMU_RATE_HZ=400)

add_executable(imu_app ${P}/app/main.c)
target_link_libraries(imu_app PRIVATE imu)
