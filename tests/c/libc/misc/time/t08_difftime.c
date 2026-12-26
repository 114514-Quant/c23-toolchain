// FEATURES: libc.time.difftime libc.time.time_t
// EXIT: 0
// ORACLE: any
#include <time.h>

int main(void) {
    time_t a = 1600000000;
    if (difftime(a + 5, a) != 5.0) return 1;
    if (difftime(a, a + 5) != -5.0) return 2;
    if (difftime(a, a) != 0.0) return 3;
    if (difftime(0, -86400) != 86400.0) return 4;
    if (difftime(-1, 0) != -1.0) return 5;
    double d = difftime(2000000000, 0);
    if (d != 2000000000.0) return 6;
    return 0;
}
