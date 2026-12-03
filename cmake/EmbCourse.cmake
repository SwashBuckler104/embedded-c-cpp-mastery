# EmbCourse.cmake - discovers lessons, examples and exercises and turns them into
# executables and CTest tests. Conventions (see CLAUDE.md):
#
#   NN_module/NN_topic/examples/<name>.c|.cpp          -> exm_<NN>_<topic>_<name>      label: example
#   NN_module/NN_topic/examples/<name>/ (several files) -> exm_<NN>_<topic>_<name>      label: example
#   NN_module/NN_topic/examples/demo_ub_<name>.c|.cpp  -> demo_ub_<NN>_<topic>_<name>  label: demo_ub
#   NN_module/NN_topic/exercises/<ex>/                 -> ex_<NN>_<topic>_<ex>         label: exercise
#                                                         sol_<NN>_<topic>_<ex>        label: solution
#
# An exercise directory holds test.c|test.cpp plus either
#   exercise.c|cpp + solution.c|cpp          (implement / find-the-bug)
#   exercise/ + solution/ directories        (multi-file, or per-variant headers)
#   answer.txt + solution.txt                (predict-the-output / quiz)
# An optional shared header (api.h / api.hpp) sits next to test.c.
#
# Source markers (scanned in example and exercise sources):
#   EMB-EXPECT(<sanitizer>): <regex>   demo_ub only: register a test under that
#                                      sanitizer that passes only if the
#                                      sanitizer report matches <regex>
#   EMB-COMPILE-OPTIONS: <flags>       extra compile flags for this one target

set(EMB_STRICT_WARNINGS
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror)

# Modules whose example/solution tests also get the "tsan" label.
set(EMB_TSAN_MODULES "04")

function(emb_apply_settings target)
  set_target_properties(${target} PROPERTIES
    C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
    CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
  target_compile_options(${target} PRIVATE
    ${EMB_STRICT_WARNINGS}
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti>)
  target_include_directories(${target} PRIVATE
    ${PROJECT_SOURCE_DIR}/common/include ${PROJECT_SOURCE_DIR}/common/test)
  if(EMB_SANITIZER STREQUAL "asan-ubsan")
    # float-cast-overflow is part of Clang's "undefined" group but not GCC's.
    set(_san -fsanitize=address,undefined,float-cast-overflow
             -fno-sanitize-recover=undefined,float-cast-overflow -fno-omit-frame-pointer)
  elseif(EMB_SANITIZER STREQUAL "tsan")
    set(_san -fsanitize=thread -fno-omit-frame-pointer)
  else()
    set(_san "")
  endif()
  if(_san)
    target_compile_options(${target} PRIVATE ${_san})
    target_link_options(${target} PRIVATE ${_san})
  endif()
  target_link_libraries(${target} PRIVATE Threads::Threads m)
endfunction()

# Environment every test gets under a sanitizer build.
function(_emb_test_env test)
  set(_env
    "ASAN_OPTIONS=detect_stack_use_after_return=1:strict_string_checks=1:detect_leaks=1"
    "UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1"
    "TSAN_OPTIONS=halt_on_error=1:second_deadlock_stack=1")
  set_tests_properties(${test} PROPERTIES ENVIRONMENT "${_env}")
endfunction()

# Sources whose contents are scanned at configure time (markers, includes)
# must trigger a re-configure when edited.
function(_emb_watch)
  set_property(DIRECTORY ${PROJECT_SOURCE_DIR} APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ARGN})
endfunction()

function(_emb_uses_freertos out)
  set(_uses OFF)
  _emb_watch(${ARGN})
  foreach(f ${ARGN})
    file(STRINGS ${f} _hit REGEX "#include [\"<]FreeRTOS.h[\">]")
    if(_hit)
      set(_uses ON)
    endif()
  endforeach()
  set(${out} ${_uses} PARENT_SCOPE)
endfunction()

function(_emb_link_extras target)
  _emb_uses_freertos(_rtos ${ARGN})
  if(_rtos)
    target_link_libraries(${target} PRIVATE emb_freertos)
  endif()
endfunction()

function(_emb_marker_options target)
  _emb_watch(${ARGN})
  foreach(f ${ARGN})
    file(STRINGS ${f} _opts REGEX "EMB-COMPILE-OPTIONS:")
    foreach(line ${_opts})
      string(REGEX REPLACE ".*EMB-COMPILE-OPTIONS:[ ]*" "" _flags "${line}")
      string(REGEX REPLACE "[ ]*\\*/.*$" "" _flags "${_flags}") # allow /* ... */ on one line
      separate_arguments(_flags UNIX_COMMAND "${_flags}")
      target_compile_options(${target} PRIVATE ${_flags})
    endforeach()
  endforeach()
endfunction()

function(_emb_add_test target labels)
  add_test(NAME ${target} COMMAND ${EMB_TEST_LAUNCHER} $<TARGET_FILE:${target}>)
  set_tests_properties(${target} PROPERTIES LABELS "${labels}" TIMEOUT ${EMB_TEST_TIMEOUT})
  if(EMB_SANITIZER)
    _emb_test_env(${target})
  endif()
  # FreeRTOS POSIX-port tests measure behaviour in ticks, but a task's work and
  # wake-up latency are host wall-clock time: CPU contention from tests running
  # in parallel would distort them. Run them alone.
  _emb_uses_freertos(_rtos ${ARGN})
  if(_rtos)
    set_tests_properties(${target} PROPERTIES RUN_SERIAL TRUE)
  endif()
endfunction()

function(_emb_sources_in dir out)
  file(GLOB _s CONFIGURE_DEPENDS ${dir}/*.c ${dir}/*.cpp)
  set(${out} ${_s} PARENT_SCOPE)
endfunction()

function(emb_add_example mod topic path)
  get_filename_component(stem ${path} NAME_WE)
  if(IS_DIRECTORY ${path})
    get_filename_component(stem ${path} NAME)
    _emb_sources_in(${path} srcs)
    if(NOT srcs)
      return()
    endif()
  else()
    set(srcs ${path})
  endif()

  _emb_uses_freertos(_rtos ${srcs})
  if(_rtos AND NOT EMB_WITH_FREERTOS)
    return() # FreeRTOS lessons are only built with -DEMB_WITH_FREERTOS=ON
  endif()

  if(stem MATCHES "^demo_ub_(.*)$")
    set(target demo_ub_${mod}_${topic}_${CMAKE_MATCH_1})
    add_executable(${target} ${srcs})
    emb_apply_settings(${target})
    _emb_marker_options(${target} ${srcs})
    _emb_link_extras(${target} ${srcs})
    # Register a test only when the demo declares what the current sanitizer
    # must report; the test passes only if that report appears.
    foreach(f ${srcs})
      file(STRINGS ${f} _exp REGEX "EMB-EXPECT\\(${EMB_SANITIZER}\\):")
      foreach(line ${_exp})
        if(EMB_SANITIZER)
          string(REGEX REPLACE ".*EMB-EXPECT\\([a-z-]+\\):[ ]*" "" _re "${line}")
          add_test(NAME ${target} COMMAND ${EMB_TEST_LAUNCHER} $<TARGET_FILE:${target}>)
          set_tests_properties(${target} PROPERTIES
            LABELS "demo_ub;m${mod}" PASS_REGULAR_EXPRESSION "${_re}"
            TIMEOUT ${EMB_TEST_TIMEOUT})
          _emb_test_env(${target})
        endif()
      endforeach()
    endforeach()
    return()
  endif()

  set(target exm_${mod}_${topic}_${stem})
  add_executable(${target} ${srcs})
  emb_apply_settings(${target})
  _emb_marker_options(${target} ${srcs})
  _emb_link_extras(${target} ${srcs})
  target_link_libraries(${target} PRIVATE emb_test)
  set(labels "example;m${mod}")
  if(mod IN_LIST EMB_TSAN_MODULES)
    list(APPEND labels tsan)
  endif()
  _emb_add_test(${target} "${labels}" ${srcs})
endfunction()

function(emb_add_exercise mod topic dir)
  get_filename_component(exname ${dir} NAME)
  if(EXISTS ${dir}/test.cpp)
    set(test_src ${dir}/test.cpp)
    set(ext cpp)
  elseif(EXISTS ${dir}/test.c)
    set(test_src ${dir}/test.c)
    set(ext c)
  else()
    message(FATAL_ERROR "exercise ${dir} has no test.c or test.cpp")
  endif()

  foreach(variant ex sol)
    if(variant STREQUAL "ex")
      set(impl exercise)
      set(answer answer.txt)
      set(label exercise)
    else()
      set(impl solution)
      set(answer solution.txt)
      set(label solution)
    endif()

    set(srcs ${test_src})
    set(inc "")
    set(answer_def "")
    if(EXISTS ${dir}/${impl}.${ext})
      list(APPEND srcs ${dir}/${impl}.${ext})
    elseif(IS_DIRECTORY ${dir}/${impl})
      _emb_sources_in(${dir}/${impl} more)
      list(APPEND srcs ${more})
      set(inc ${dir}/${impl})
    elseif(EXISTS ${dir}/${answer})
      set(answer_def "EMB_ANSWER_FILE=\"${dir}/${answer}\"")
    else()
      message(FATAL_ERROR "exercise ${dir}: need ${impl}.${ext}, ${impl}/ or ${answer}")
    endif()

    _emb_uses_freertos(_rtos ${srcs})
    if(_rtos AND NOT EMB_WITH_FREERTOS)
      return()
    endif()

    set(target ${variant}_${mod}_${topic}_${exname})
    add_executable(${target} ${srcs})
    emb_apply_settings(${target})
    target_include_directories(${target} PRIVATE ${dir} ${inc})
    _emb_marker_options(${target} ${srcs})
    if(answer_def)
      target_compile_definitions(${target} PRIVATE ${answer_def})
    endif()
    _emb_link_extras(${target} ${srcs})
    target_link_libraries(${target} PRIVATE emb_test)
    set(labels "${label};m${mod}")
    if(variant STREQUAL "sol" AND mod IN_LIST EMB_TSAN_MODULES)
      list(APPEND labels tsan)
    endif()
    _emb_add_test(${target} "${labels}" ${srcs})
  endforeach()
endfunction()

function(emb_add_topic mod topic_dir)
  # Topics with a README.md are converted to plain standalone programs and
  # are checked by tools/check_code.sh instead (see CLAUDE.md).
  if(EXISTS ${topic_dir}/README.md)
    return()
  endif()
  get_filename_component(topic_full ${topic_dir} NAME)
  string(REGEX REPLACE "^[0-9][0-9]_" "" topic ${topic_full})

  # Examples: single files and multi-file directories.
  file(GLOB ex_items CONFIGURE_DEPENDS ${topic_dir}/examples/*)
  foreach(item ${ex_items})
    if(IS_DIRECTORY ${item} OR item MATCHES "\\.(c|cpp)$")
      emb_add_example(${mod} ${topic} ${item})
    endif()
  endforeach()

  file(GLOB ex_dirs CONFIGURE_DEPENDS LIST_DIRECTORIES true ${topic_dir}/exercises/*)
  foreach(d ${ex_dirs})
    if(IS_DIRECTORY ${d})
      emb_add_exercise(${mod} ${topic} ${d})
    endif()
  endforeach()
endfunction()

function(emb_add_all_modules)
  file(GLOB modules CONFIGURE_DEPENDS LIST_DIRECTORIES true ${PROJECT_SOURCE_DIR}/[0-9][0-9]_*)
  foreach(m ${modules})
    if(NOT IS_DIRECTORY ${m})
      continue()
    endif()
    get_filename_component(mname ${m} NAME)
    string(SUBSTRING ${mname} 0 2 mod)
    file(GLOB topics CONFIGURE_DEPENDS LIST_DIRECTORIES true ${m}/[0-9][0-9]_*)
    foreach(t ${topics})
      if(IS_DIRECTORY ${t})
        emb_add_topic(${mod} ${t})
      endif()
    endforeach()
  endforeach()
endfunction()
