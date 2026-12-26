// FEATURES: libc.string.memccpy
// ORACLE: any
// C23 7.26.1.2: when c does not occur in the first n bytes of s2, all n
// bytes are copied and NULL is returned.
#include <string.h>

int main(void) {
    char d[6] = "zzzzz";

    if (memccpy(d, "abcde", 'x', 5) != NULL) return 1;
    if (d[0] != 'a' || d[4] != 'e') return 2; /* all 5 bytes copied */
    return 0;
}
