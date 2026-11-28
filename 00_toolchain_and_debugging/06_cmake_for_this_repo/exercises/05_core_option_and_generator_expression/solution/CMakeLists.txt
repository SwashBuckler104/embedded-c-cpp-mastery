cmake_minimum_required(VERSION 3.16)
project(logging LANGUAGES C)

set(P ${CMAKE_CURRENT_SOURCE_DIR}/../project)

option(LOG_ENABLED "Log over the UART (OFF: compile logging out)" ON)
if(LOG_ENABLED)
  set(LOG_SOURCE ${P}/src/log_uart.c)
else()
  set(LOG_SOURCE ${P}/src/log_null.c)
endif()

add_library(log STATIC ${LOG_SOURCE})
target_include_directories(log PUBLIC ${P}/include)
# A generator expression is evaluated per configuration at build-generation
# time, so it also works with multi-config generators (Ninja Multi-Config, IDEs)
# where CMAKE_BUILD_TYPE is meaningless.
target_compile_definitions(log PRIVATE $<$<CONFIG:Debug>:LOG_VERBOSE=1>)

add_executable(log_demo ${P}/app/main.c)
target_link_libraries(log_demo PRIVATE log)
