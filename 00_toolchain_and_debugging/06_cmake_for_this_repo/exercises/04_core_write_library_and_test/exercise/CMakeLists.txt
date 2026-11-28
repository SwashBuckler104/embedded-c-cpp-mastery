cmake_minimum_required(VERSION 3.16)
project(filter_project LANGUAGES C)

set(P ${CMAKE_CURRENT_SOURCE_DIR}/../project)

# TODO:
#  1. a static library "filter" from ${P}/src/filter.c, whose users get ${P}/include
#  2. an executable "filter_demo" from ${P}/app/main.c, linked to filter
#  3. testing enabled, an executable "filter_test" from ${P}/tests/test_filter.c,
#     registered as a CTest test named "filter_test" with the label "unit"
