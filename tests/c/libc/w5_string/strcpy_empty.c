// FEATURES: libc.string.strcpy
// ORACLE: any
// C23 7.26.2.3: strcpy copies including the terminating null; bytes past
// the null are untouched.
#include <string.h>

int main(void) {
    char d[8] = "1234567";

    if (strcpy(d, "") != d) return 1;
    if (d[0] != 0) return 2;
    if (d[1] != '2') return 3;               /* only the null was written */
    if (strcpy(d, "xy") != d) return 4;
    if (d[0] != 'x' || d[1] != 'y' || d[2] != 0) return 5;
    if (d[3] != '4') return 6;
    return 0;
}
