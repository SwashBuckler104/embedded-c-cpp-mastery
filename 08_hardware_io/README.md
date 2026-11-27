# 08 — Hardware I/O: Registers, Fields and HALs

Java I/O talks to files through the OS. Firmware talks to **hardware registers** at fixed
addresses. This module covers memory-mapped I/O, type-safe register fields, and the HAL +
mock pattern that lets you unit-test drivers on your PC.

> Java origin: `08_io_java` (planned topics: streams, readers/writers, NIO)

## Action Plan
- [x] Memory-mapped registers: `volatile` struct overlay, `offsetof` checks, read-modify-write vs atomic `BSRR` (`src/_1_memory_mapped_registers.cpp`)
- [x] Type-safe register fields with templates: masks generated, oversize values rejected at compile time (`src/_2_type_safe_register_fields.cpp`)
- [x] HAL interface + mock UART, a tested command shell (`src/_3_hal_and_mock_uart.cpp`)
- [ ] Polling vs interrupt-driven vs DMA I/O for a UART
- [ ] I2C and SPI transactions: start/stop, ACK/NACK, CPOL/CPHA
- [ ] Reading a vendor SVD file / CMSIS headers and mapping them to your types
- [ ] Retargeting `printf` to a UART (`_write` syscall)
- [ ] Debouncing a GPIO button input

## Notes
- [`notes/_1_memory_mapped_io.md`](notes/_1_memory_mapped_io.md)

## Structure
- `notes/` — reference notes
- `worksheet/` — practice copies with `// TODO:` markers
- `src/` — reference solutions (registers are simulated in RAM so everything runs on a PC)
