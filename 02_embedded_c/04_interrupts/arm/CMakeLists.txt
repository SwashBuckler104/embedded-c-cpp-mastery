# Bare-metal Cortex-M4 interrupt demo: built only by the arm-cross preset.
# Reuses the startup code and linker script of 03_memory_deep_dive/01_storage_layout.
set(LAYOUT ${PROJECT_SOURCE_DIR}/03_memory_deep_dive/01_storage_layout/arm)
add_executable(irq_demo_cm4 irq_demo.c ${LAYOUT}/startup_cm4.c)
set_target_properties(irq_demo_cm4 PROPERTIES SUFFIX ".elf" C_STANDARD 17 C_EXTENSIONS OFF)
target_compile_options(irq_demo_cm4 PRIVATE ${EMB_STRICT_WARNINGS} -Os -g)
target_link_options(irq_demo_cm4 PRIVATE
  -T${LAYOUT}/cortex_m4.ld
  -nostartfiles
  -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/irq_demo_cm4.map)
set_property(TARGET irq_demo_cm4 APPEND PROPERTY LINK_DEPENDS ${LAYOUT}/cortex_m4.ld)
add_custom_command(TARGET irq_demo_cm4 POST_BUILD COMMAND ${CMAKE_SIZE} $<TARGET_FILE:irq_demo_cm4>)
