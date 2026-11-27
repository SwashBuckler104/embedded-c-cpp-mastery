# Toolchain file for cross-compiling to an ARM Cortex-M (bare metal).
#
# Usage:
#   cmake -B build-arm -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
#
# Notes:
# - Requires the GNU Arm Embedded toolchain (arm-none-eabi-g++) on your PATH.
# - The learning examples in this repo target the host (they use printf and,
#   in 09_concurrency, std::thread to simulate interrupts). On a real MCU you
#   copy the *patterns* (ring buffer, register fields, pools...) into firmware
#   that has its own startup code and linker script. See 10_memory_and_toolchain.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER   arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_OBJCOPY      arm-none-eabi-objcopy)
set(CMAKE_SIZE         arm-none-eabi-size)

# Don't try to link a test program (there is no OS to run it).
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Cortex-M4F example — change to match your chip.
set(MCU_FLAGS "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard")

set(CMAKE_CXX_FLAGS_INIT
    "${MCU_FLAGS} -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-threadsafe-statics")
set(CMAKE_EXE_LINKER_FLAGS_INIT
    "${MCU_FLAGS} -Wl,--gc-sections --specs=nano.specs --specs=nosys.specs")
