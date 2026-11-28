# Bare-metal Cortex-M4 image: built only by the arm-cross preset.
#   cmake --preset arm-cross && cmake --build --preset arm-cross
add_executable(storage_layout_cm4 startup_cm4.c main.c)
set_target_properties(storage_layout_cm4 PROPERTIES SUFFIX ".elf" C_STANDARD 17 C_EXTENSIONS OFF)
target_compile_options(storage_layout_cm4 PRIVATE ${EMB_STRICT_WARNINGS} -Os -g)
target_link_options(storage_layout_cm4 PRIVATE
  -T${CMAKE_CURRENT_SOURCE_DIR}/cortex_m4.ld
  -nostartfiles
  -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/storage_layout_cm4.map)
set_property(TARGET storage_layout_cm4 APPEND PROPERTY LINK_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/cortex_m4.ld)
add_custom_command(TARGET storage_layout_cm4 POST_BUILD
  COMMAND ${CMAKE_SIZE} $<TARGET_FILE:storage_layout_cm4>
  COMMENT "text = code + rodata (+ .data image)   data = initialised RAM   bss = zeroed RAM")
