// FEATURES: libc.time.clock libc.time.clock_t libc.time.CLOCKS_PER_SEC
// EXIT: 0
// ORACLE: any
#include <time.h>

int main(void) {
    if (CLOCKS_PER_SEC <= 0) return 1;
    clock_t a = clock();
    if (a == (clock_t)-1) return 2;
    clock_t b = clock();
    if (b < a) return 3;
    return 0;
}
