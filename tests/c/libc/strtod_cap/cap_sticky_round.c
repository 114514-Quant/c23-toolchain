/* The dropped tail decides the rounding direction through its sticky bit:
 * a value exactly at a rounding tie rounds to even, a value with any
 * nonzero dropped digit beyond the tie rounds away from it (ELEC-789). */
// FEATURES: libc.stdlib.strtod libc.stdlib.strtof libc.stdlib.strtold
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char buf[8200];

static void mk(const char *head, long zeros, const char *tail) {
    size_t n = 0;
    const char *s;
    for (s = head; *s; s++) buf[n++] = *s;
    while (zeros-- > 0) buf[n++] = '0';
    buf[n] = 0;
    if (tail) strcat(buf, tail);
}

int main(void) {
    /* 9007199254740993 = 2^53 + 1 is exactly the tie between 2^53 and
     * 2^53+2: round to even -> 2^53 */
    if (strtod("9007199254740993", 0) != 9007199254740992.0) return 1;

    /* the same digits with a dropped '1' 6000 digits down are strictly
     * above the tie -> 2^53 + 2 */
    mk("9007199254740993.", 6000, "1");
    if (strtod(buf, 0) != 9007199254740994.0) return 2;
    /* same through strtold: 2^53+1 is exact in the 64-bit significand, so
     * the correctly rounded result is 2^53+1 itself */
    if (strtold(buf, 0) != 9007199254740993.0L) return 3;

    /* a dropped '0' tail keeps the exact tie -> round to even -> 2^53 */
    mk("9007199254740993.", 6000, "0");
    if (strtod(buf, 0) != 9007199254740992.0) return 4;

    /* strictly below the tie: 9007199254740992.999...9 (6000 nines) */
    {
        char s[6100];
        strcpy(s, "9007199254740992.");
        memset(s + 17 + 1, '9', 6000);
        s[17 + 1 + 6000] = 0;
        if (strtod(s, 0) != 9007199254740992.0) return 5;
    }

    printf("cap_sticky_round ok\n");
    return 0;
}
