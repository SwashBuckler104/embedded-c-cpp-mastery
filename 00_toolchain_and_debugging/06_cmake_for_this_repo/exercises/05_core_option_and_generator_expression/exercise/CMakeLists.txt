cmake_minimum_required(VERSION 3.16)
project(logging LANGUAGES C)

set(P ${CMAKE_CURRENT_SOURCE_DIR}/../project)

# TODO: an option LOG_ENABLED (default ON) that selects log_uart.c (ON) or
# log_null.c (OFF), and LOG_VERBOSE=1 defined for the Debug configuration only.
add_library(log STATIC ${P}/src/log_uart.c)
target_include_directories(log PUBLIC ${P}/include)

add_executable(log_demo ${P}/app/main.c)
target_link_libraries(log_demo PRIVATE log)
