// FEATURES: libc.string.strlen
// ORACLE: any
// C23 7.26.6.3: strlen returns the number of bytes before the null.
#include <string.h>

int main(void) {
    static const char odd[6] = {0, 'a', 0, 'b', 'c', 0};
    char longs[301];
    int i;

    if (strlen("") != 0) return 1;
    if (strlen("z") != 1) return 2;
    if (strlen(odd + 1) != 1) return 3;      /* unaligned start */
    if (strlen(odd + 3) != 2) return 4;
    for (i = 0; i < 300; i++)
        longs[i] = 'k';
    longs[300] = 0;
    if (strlen(longs) != 300) return 5;
    return 0;
}
