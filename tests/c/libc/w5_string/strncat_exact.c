// FEATURES: libc.string.strncat
// ORACLE: any
// C23 7.26.3.2: strncat appends at most n characters plus a null;
// n == 0 appends only the null.
#include <string.h>

int main(void) {
    char d[16];

    strcpy(d, "ab");
    if (strncat(d, "cdef", 2) != d) return 1;
    if (d[0] != 'a' || d[1] != 'b' || d[2] != 'c' || d[3] != 'd') return 2;
    if (d[4] != 0) return 3;                 /* terminated after n chars */

    strcpy(d, "ab");
    if (strncat(d, "cdef", 0) != d) return 4;
    if (d[2] != 0) return 5;                 /* only the null appended */
    return 0;
}
