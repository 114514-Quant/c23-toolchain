// FEATURES: libc.string.strlen
// ORACLE: any
#include <string.h>

int main(void) {
    if (strlen("") != 0) return 1;
    if (strlen("a") != 1) return 2;
    if (strlen("hello") != 5) return 3;
    {
        const char s[4] = {'a', 0, 'b', 0};
        if (strlen(s) != 1) return 4;        /* stops at the first null */
    }
    return 0;
}
