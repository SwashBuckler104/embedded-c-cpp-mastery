/*
 * cortex_m4.ld - annotated linker script for a Cortex-M4 with 512 KB flash at
 * 0x08000000 and 128 KB SRAM at 0x20000000 (an STM32F4-class layout).
 *
 * The linker's job: place every input section from every object file at an
 * address in a MEMORY region, and define symbols the startup code uses to
 * finish the job at reset (copy .data, zero .bss, set the stack pointer).
 *
 *  FLASH 0x08000000                       SRAM 0x20000000
 *  +--------------------+                 +--------------------+ <- _sdata
 *  | .isr_vector        | vector table    | .data (RAM copy)   |
 *  | .text              | code            +--------------------+ <- _edata, _sbss
 *  | .rodata            | consts, strings | .bss (zeroed)      |
 *  +--------------------+ <- _sidata      +--------------------+ <- _ebss
 *  | .data load image   | initial values  | heap (grows up)    |   (if used)
 *  +--------------------+                 |        ...         |
 *                                         | stack (grows down) |
 *                                         +--------------------+ <- _estack (top of RAM)
 */

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

/* Initial main stack pointer: the end of RAM (the stack grows down). */
_estack = ORIGIN(RAM) + LENGTH(RAM);

/* Reserve space so the link FAILS if static data leaves too little room. */
_min_stack_size = 0x1000;  /* 4 KB */
_min_heap_size  = 0x0;     /* no heap in this design */

ENTRY(Reset_Handler)

SECTIONS
{
    /* The vector table must be first in flash: at reset the core loads SP
     * from address 0x0 (aliased to the start of flash) and PC from 0x4.
     * KEEP() stops --gc-sections from discarding it, since nothing calls it. */
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } > FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)            /* -ffunction-sections puts each function here */
        *(.glue_7) *(.glue_7t)
        KEEP(*(.init)) KEEP(*(.fini))
        . = ALIGN(4);
        _etext = .;
    } > FLASH

    .rodata :
    {
        . = ALIGN(4);
        *(.rodata)
        *(.rodata*)          /* const objects, string literals, jump tables */
        . = ALIGN(4);
    } > FLASH

    /* Exception unwinding tables (present even with -fno-exceptions when
     * linking some libgcc helpers); harmless to keep. */
    .ARM.exidx : { *(.ARM.exidx* .gnu.linkonce.armexidx.*) } > FLASH

    /* .data runs from RAM (VMA) but its initial contents are stored in flash
     * (LMA), right after .rodata. "AT> FLASH" sets the load address.
     * _sidata = where the image is in flash; _sdata/_edata = where it goes. */
    _sidata = LOADADDR(.data);
    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT> FLASH

    /* .bss takes no flash at all: only its size is recorded. The reset
     * handler zeroes [_sbss, _ebss). NOLOAD-style COMMON symbols also land here. */
    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    /* .noinit: RAM that the reset handler deliberately does NOT touch, so a
     * crash record survives a software reset (see exercise 06). */
    .noinit (NOLOAD) :
    {
        . = ALIGN(4);
        *(.noinit)
        *(.noinit*)
        . = ALIGN(4);
    } > RAM

    /* Fails the link if heap + minimum stack no longer fit in what's left. */
    ._user_heap_stack (NOLOAD) :
    {
        . = ALIGN(8);
        PROVIDE(end = .);
        . = . + _min_heap_size;
        . = . + _min_stack_size;
        . = ALIGN(8);
    } > RAM

    /DISCARD/ :
    {
        libc.a(*) libm.a(*) libgcc.a(*)   /* never pull library .data/.bss we didn't ask for */
    }
}
