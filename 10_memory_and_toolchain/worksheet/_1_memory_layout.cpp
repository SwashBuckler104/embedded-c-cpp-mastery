// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 10_memory_and_toolchain / _1_memory_layout
// Java equivalent: module 10_jvm_internals (heap, stack, metaspace)
//
// There's no JVM managing memory for you. The LINKER places every variable
// into a section, and the startup code prepares them before main():
//
//   .text    code                                  -> FLASH
//   .rodata  const / constexpr data, string literals -> FLASH
//   .data    initialised globals  (int x = 5;)      -> FLASH copy, copied to RAM at boot
//   .bss     zero-initialised globals (int y;)      -> RAM, zeroed at boot
//   heap     malloc/new (often disabled!)            -> RAM, grows up
//   stack    locals, return addresses                -> RAM, grows down
//
// Run this on your PC and compare the addresses. Then try:
//   size build/10_memory_and_toolchain___1_memory_layout
// which prints text/data/bss sizes — the exact tool you'll use on firmware
// (arm-none-eabi-size firmware.elf).

#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "emb/check.hpp"

const uint32_t kRodataTable[4] = {1, 2, 3, 4};     // .rodata (flash)
uint32_t g_data_var = 0xC0FFEE;                    // .data  (RAM, init from flash)
uint32_t g_bss_var;                                // .bss   (RAM, zeroed)
static uint8_t g_bss_buffer[1024];                 // .bss — big buffers belong here, not the stack

uintptr_t addr(const void* p) { return reinterpret_cast<uintptr_t>(p); }

void some_function() {}   // lives in .text (taking &main is not allowed in C++)

// Recursion eats the stack — the #1 cause of mysterious crashes on MCUs with
// only a few KB of stack. Measure the stack used per call frame.
uintptr_t stack_depth_probe(int depth, uintptr_t top) {
    volatile uint8_t local[64];   // force a real frame
    local[0] = static_cast<uint8_t>(depth);
    // TODO: at depth 0 return how far the stack grew: top - address of local[0]; else recurse with depth-1
}

int main() {
    int stack_var = 0;
    void* heap_ptr = std::malloc(16);   // just to see where the heap is; avoid in firmware

    std::printf("%-8s %-18s %s\n", "section", "address", "example");
    std::printf("%-8s 0x%016lx %s\n", ".text", static_cast<unsigned long>(reinterpret_cast<uintptr_t>(&some_function)), "some_function()");
    std::printf("%-8s 0x%016lx %s\n", ".rodata", static_cast<unsigned long>(addr(kRodataTable)), "kRodataTable");
    std::printf("%-8s 0x%016lx %s\n", ".data", static_cast<unsigned long>(addr(&g_data_var)), "g_data_var");
    std::printf("%-8s 0x%016lx %s\n", ".bss", static_cast<unsigned long>(addr(&g_bss_var)), "g_bss_var");
    std::printf("%-8s 0x%016lx %s\n", "heap", static_cast<unsigned long>(addr(heap_ptr)), "malloc(16)");
    std::printf("%-8s 0x%016lx %s\n", "stack", static_cast<unsigned long>(addr(&stack_var)), "local int");

    // .bss is guaranteed zero before main() — the startup code did it.
    EMB_CHECK(g_bss_var == 0);
    EMB_CHECK(g_bss_buffer[1023] == 0);
    EMB_CHECK(g_data_var == 0xC0FFEE);
    EMB_CHECK(kRodataTable[3] == 4);

    const uintptr_t used = stack_depth_probe(10, addr(&stack_var));
    std::printf("10 recursive calls used ~%lu bytes of stack (~%lu per call)\n",
                static_cast<unsigned long>(used), static_cast<unsigned long>(used / 10));
    EMB_CHECK(used >= 10 * 64);

    std::free(heap_ptr);
    return emb::report("10_memory_and_toolchain/_1_memory_layout");
}
