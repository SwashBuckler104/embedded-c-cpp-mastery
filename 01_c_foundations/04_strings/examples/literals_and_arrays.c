/*
 * literals_and_arrays.c - a C string is a char array that ends at the first '\0'
 *
 * A string literal ("IMU") is a static, read-only array of chars. A char
 * array initialised from a literal (char name[] = "IMU") is your own
 * writable copy. strlen counts characters up to the first '\0'; sizeof
 * counts the whole array.
 *
 *   char name[] = "IMU";        name:  | 'I' | 'M' | 'U' | '\0' |   4 bytes, yours
 *   const char *label = "IMU";  label: | ptr | --> "IMU\0" in read-only memory
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g literals_and_arrays.c -o literals_and_arrays && ./literals_and_arrays
 */
#include <stdio.h>
#include <string.h>

int main(void) {
    printf("--- 1. An array copy vs a pointer to a literal ---\n");
    char name[] = "IMU";       /* 4-byte writable array */
    const char *label = "IMU"; /* pointer to a read-only literal */
    name[0] = 'i';             /* fine: our own copy */
    printf("name = \"%s\" after name[0] = 'i'\n", name);
    printf("sizeof name   = %zu   (3 characters + '\\0')\n", sizeof name);
    printf("sizeof label  = %zu   (just a pointer)\n", sizeof label);
    printf("strlen(label) = %zu\n", strlen(label));
    /* label[0] = 'i' would write to read-only memory: undefined behaviour, and
     * a crash on Linux (demo_ub_modify_literal.c). In C a literal's type is
     * char[4], not const char[4], so always point at literals with const char *. */

    printf("\n--- 2. The first '\\0' ends the string ---\n");
    const char packed[] = "ab\0cd"; /* 6 bytes: a b \0 c d \0 */
    printf("sizeof packed  = %zu\n", sizeof packed);
    printf("strlen(packed) = %zu   (stops at the embedded '\\0')\n", strlen(packed));
    printf("packed + 3     = \"%s\"\n", packed + 3);

    printf("\n--- 3. An exact-size array has no terminator ---\n");
    /* Legal C (an error in C++): exactly 3 chars, no room for '\0'. Useful for
     * fixed-width fields in wire formats; fatal if passed to strlen or %s. */
    const char tag[3] = "GGA";
    printf("sizeof tag = %zu\n", sizeof tag);
    /* %.*s prints at most that many chars, so it never looks for a '\0'. */
    printf("tag printed with %%.*s: \"%.*s\"\n", (int)sizeof tag, tag);

    printf("\n--- 4. Adjacent literals are joined by the compiler ---\n");
    const char *msg = "temp=" "21" "C";
    printf("\"temp=\" \"21\" \"C\" is \"%s\"\n", msg);

    printf("\n--- 5. Compare strings by content, never with == ---\n");
    char a[] = "GPS";
    const char *b = "GPS";
    printf("a == b?          %s   (two different arrays)\n", (const char *)a == b ? "yes" : "no");
    printf("strcmp(a, b)   = %d   (0 means same contents)\n", strcmp(a, b));
    printf("strncmp(\"GPGGA\", \"GPRMC\", 2) = %d   (the first 2 chars match)\n",
           strncmp("GPGGA", "GPRMC", 2));
    printf("strcmp(\"abc\", \"abd\") < 0?  %s\n", strcmp("abc", "abd") < 0 ? "yes" : "no");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. An array copy vs a pointer to a literal ---
 *   name = "iMU" after name[0] = 'i'
 *   sizeof name   = 4   (3 characters + '\0')
 *   sizeof label  = 8   (just a pointer)
 *   strlen(label) = 3
 *
 *   --- 2. The first '\0' ends the string ---
 *   sizeof packed  = 6
 *   strlen(packed) = 2   (stops at the embedded '\0')
 *   packed + 3     = "cd"
 *
 *   --- 3. An exact-size array has no terminator ---
 *   sizeof tag = 3
 *   tag printed with %.*s: "GGA"
 *
 *   --- 4. Adjacent literals are joined by the compiler ---
 *   "temp=" "21" "C" is "temp=21C"
 *
 *   --- 5. Compare strings by content, never with == ---
 *   a == b?          no   (two different arrays)
 *   strcmp(a, b)   = 0   (0 means same contents)
 *   strncmp("GPGGA", "GPRMC", 2) = 0   (the first 2 chars match)
 *   strcmp("abc", "abd") < 0?  yes
 */
