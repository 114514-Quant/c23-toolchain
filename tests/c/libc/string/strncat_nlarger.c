// FEATURES: libc.string.strncat
// ORACLE: any
#include <string.h>

int main(void) {
    char b[16] = "ab";

    /* n larger than the source length: the whole source is appended */
    strncat(b, "cd", 10);
    if (b[0] != 'a' || b[1] != 'b' || b[2] != 'c' || b[3] != 'd') return 1;
    if (b[4] != 0) return 2;
    /* n == 0: nothing is appended, still terminated */
    if (strncat(b, "ef", 0) != b) return 3;
    if (b[4] != 0) return 4;
    return 0;
}
