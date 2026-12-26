/* Negative cases: truncated forms must convert exactly the same prefix as
 * before the fix, with the same endptr — long strings around them must
 * behave identically too (ELEC-789). */
// FEATURES: libc.stdlib.strtod libc.stdlib.strtof libc.stdlib.strtold
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static char buf[8200];

static void mk(const char *head, long zeros, const char *tail) {
    strcpy(buf, head);
    memset(buf + strlen(buf), '0', (size_t)zeros);
    strcat(buf, tail);
}

static int fails = 0;
static void chk(const char *tag, int ok) {
    if (!ok) { printf("FAIL %s\n", tag); fails++; }
}

int main(void) {
    char *end;
    double d;

    /* "0x" converts only the leading 0 */
    {
        const char *s = "0x";
        d = strtod(s, &end);
        chk("n1", d == 0.0 && end == s + 1);
    }

    /* "1e" converts only the leading 1 */
    {
        const char *s = "1e";
        d = strtod(s, &end);
        chk("n2", d == 1.0 && end == s + 1);
    }

    /* "." converts nothing */
    {
        const char *s = ".";
        d = strtod(s, &end);
        chk("n3", d == 0.0 && end == s);
    }

    /* long forms of the same shapes still convert fully */
    mk("0x", 1000, ""); /* 0x000...0 is a valid hex zero */
    d = strtod(buf, &end);
    chk("n4", d == 0.0 && end == buf + strlen(buf));

    d = strtod("1e5", &end);
    chk("n5", d == 100000.0);

    /* "1e" followed by 6000 zeros: exponent 0, whole string consumed */
    mk("1e", 6000, "");
    d = strtod(buf, &end);
    chk("n6", d == 1.0 && end == buf + strlen(buf));

    /* "0." + 6000 zeros: a valid zero, fully consumed */
    mk(".", 6000, "");
    d = strtod(buf, &end);
    chk("n7", d == 0.0 && end == buf + strlen(buf));

    /* "." + junk: still no conversion */
    mk(".", 0, "junk");
    d = strtod(buf, &end);
    chk("n8", d == 0.0 && end == buf);

    /* errno untouched on success */
    errno = 0;
    d = strtod("1.5", &end);
    chk("n9", d == 1.5 && errno == 0);

    if (fails) return 1;
    printf("cap_negatives ok\n");
    return 0;
}
