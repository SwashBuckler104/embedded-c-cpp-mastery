# Toolchain file for cross-compiling to an ARM Cortex-M (bare metal).
#
# Usage (preferred):  cmake --preset arm-cross && cmake --build --preset arm-cross
# or manually:        cmake -B build-arm -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
#
# Notes:
# - Requires the GNU Arm Embedded toolchain (arm-none-eabi-gcc) on PATH.
#   Ubuntu: `sudo apt install gcc-arm-none-eabi`.
# - Cross builds only contain the bare-metal targets in */*/arm/ directories
#   (startup code + linker script demos). Host examples and exercises need an
#   OS and run under the host presets.
# - The MCU flags must be applied to C, C++ AND assembly. If only C++ gets
#   -mcpu/-mthumb, C files are built for the toolchain's default architecture
#   (ARM state, armv4t) and the link fails or the image faults at reset.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER   arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_OBJCOPY      arm-none-eabi-objcopy CACHE FILEPATH "")
set(CMAKE_OBJDUMP      arm-none-eabi-objdump CACHE FILEPATH "")
set(CMAKE_SIZE         arm-none-eabi-size CACHE FILEPATH "")

# Don't try to link a test program while probing the compiler (no OS, no
# startup code yet).
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Cortex-M4F with single-precision FPU, hard-float ABI. Change for your chip:
#   Cortex-M0+: -mcpu=cortex-m0plus -mthumb -mfloat-abi=soft
#   Cortex-M7 : -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard
set(MCU_FLAGS "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard")

# Put every function/object in its own section so --gc-sections can drop
# unused ones (often a large flash saving).
set(CMAKE_C_FLAGS_INIT   "${MCU_FLAGS} -ffunction-sections -fdata-sections")
set(CMAKE_CXX_FLAGS_INIT
    "${MCU_FLAGS} -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-threadsafe-statics")
set(CMAKE_ASM_FLAGS_INIT "${MCU_FLAGS} -x assembler-with-cpp")
set(CMAKE_EXE_LINKER_FLAGS_INIT
    "${MCU_FLAGS} -Wl,--gc-sections -Wl,--print-memory-usage --specs=nano.specs --specs=nosys.specs")

# Search for libraries and headers only in the target environment, programs
# (code generators etc.) only on the host.
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
