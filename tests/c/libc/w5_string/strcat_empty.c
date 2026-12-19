// FEATURES: libc.string.strcat
// ORACLE: any
// C23 7.26.3.1: strcat appends at the terminator; appending "" changes
// nothing.
#include <string.h>

int main(void) {
    char d[16];

    d[0] = 0;
    if (strcat(d, "") != d) return 1;
    if (d[0] != 0) return 2;
    if (strcat(d, "ab") != d) return 3;
    if (d[0] != 'a' || d[1] != 'b' || d[2] != 0) return 4;
    if (strcat(d, "") != d) return 5;
    if (d[1] != 'b' || d[2] != 0) return 6;
    return 0;
}
