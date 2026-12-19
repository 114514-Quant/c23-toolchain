// FEATURES: libc.string_posix.strnlen
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <string.h>

int main(void) {
    if (strnlen("hello", 10) != 5) return 1;
    if (strnlen("hello", 5) != 5) return 2;
    if (strnlen("hello", 3) != 3) return 3;   /* capped at maxlen */
    if (strnlen("", 4) != 0) return 4;
    if (strnlen("abc", 0) != 0) return 5;
    return 0;
}
