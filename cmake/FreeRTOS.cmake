# FreeRTOS kernel (POSIX/Linux port) for the RTOS lessons in module 04.
# Enabled with -DEMB_WITH_FREERTOS=ON (or the "freertos" presets).
# The kernel is fetched at a pinned release tag and compiled with its own
# flags; only course code gets the strict warning set.

include(FetchContent)

set(EMB_FREERTOS_TAG "V11.2.0" CACHE STRING "FreeRTOS-Kernel git tag")

add_library(freertos_config INTERFACE)
target_include_directories(freertos_config SYSTEM INTERFACE
  ${PROJECT_SOURCE_DIR}/common/freertos)
target_compile_definitions(freertos_config INTERFACE projCOVERAGE_TEST=0)

set(FREERTOS_PORT GCC_POSIX CACHE STRING "FreeRTOS port name")
set(FREERTOS_HEAP 4 CACHE STRING "FreeRTOS heap scheme (1-5)")

FetchContent_Declare(freertos_kernel
  GIT_REPOSITORY https://github.com/FreeRTOS/FreeRTOS-Kernel.git
  GIT_TAG ${EMB_FREERTOS_TAG}
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(freertos_kernel)

# The kernel is third-party code: build it without the course's -Werror and
# without sanitizer instrumentation (its POSIX port switches threads with
# signals, which the sanitizers do not model well).
target_compile_options(freertos_kernel PRIVATE -w)
target_compile_options(freertos_kernel_port PRIVATE -w)

# Hooks and static-allocation callbacks shared by every RTOS lesson. An OBJECT
# library, so its objects are always linked: the kernel archive references
# them, and a static library listed before the kernel would be skipped.
add_library(emb_freertos OBJECT ${PROJECT_SOURCE_DIR}/common/freertos/freertos_hooks.c)
target_link_libraries(emb_freertos PUBLIC freertos_kernel freertos_config)
set_target_properties(emb_freertos PROPERTIES C_STANDARD 17 C_EXTENSIONS OFF)
target_compile_options(emb_freertos PRIVATE ${EMB_STRICT_WARNINGS})
