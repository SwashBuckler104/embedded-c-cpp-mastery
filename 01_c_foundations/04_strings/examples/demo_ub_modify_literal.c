/*
 * demo_ub_modify_literal.c - DELIBERATE undefined behaviour.
 * String literals live in a read-only section (.rodata on Linux, flash on an
 * MCU). C gives them type char[N] for historical reasons, so this compiles
 * without a warning unless you add -Wwrite-strings. Writing through the
 * pointer is UB; on Linux the page is read-only and the process gets SIGSEGV.
 * On a Cortex-M the write to flash is ignored or raises a bus fault.
 *
 * Under ASan this prints:
 *   ERROR: AddressSanitizer: SEGV on unknown address ...
 *   The signal is caused by a WRITE memory access.
 *
 * EMB-EXPECT(asan-ubsan): caused by a WRITE memory access
 */
#include <stdio.h>

static void shout(char *s) {
    s[0] = (char)(s[0] - 32); /* "make the first letter upper case" */
}

int main(void) {
    char *greeting = "hello"; /* should be const char * */
    shout(greeting);          /* UB: writes to the literal */
    printf("%s\n", greeting);
    return 0;
}
