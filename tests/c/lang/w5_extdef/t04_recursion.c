// FEATURES: lang.func.recursion
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

unsigned long fact(unsigned n) {
    return n <= 1 ? 1UL : n * fact(n - 1);
}

int main(void) {
    printf("%lu\n", fact(5));
    return 0;
}
