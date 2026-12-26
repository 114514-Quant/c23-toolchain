/* endptr semantics on long inputs: it must point one past the last
 * accepted character — for a fully consumed long string, the terminating
 * NUL.  wcstod shares the same core (ELEC-789). */
// FEATURES: libc.stdlib.strtod libc.stdlib.strtof libc.stdlib.strtold libc.wchar.wcstod
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

static char buf[8200];

static void mk(const char *head, long zeros, const char *tail) {
    size_t n = 0;
    const char *s;
    for (s = head; *s; s++) buf[n++] = *s;
    while (zeros-- > 0) buf[n++] = '0';
    for (s = tail; *s; s++) buf[n++] = *s;
    buf[n] = 0;
}

int main(void) {
    char *end;
    double d;

    /* decimal: whole string consumed, endptr at the NUL */
    mk("1.", 5000, "5");
    d = strtod(buf, &end);
    if (d != 1.0) return 1; /* 1 + 5e-5001 rounds to 1.0 */
    if (end != buf + strlen(buf)) return 2;

    /* trailing junk after the long digits: endptr at the junk */
    mk("1.", 5000, "5xyz");
    d = strtod(buf, &end);
    if (d != 1.0) return 3;
    if (end != buf + strlen(buf) - 3) return 4;

    /* hex float long form: the 8 sits 501 places past the dot, so the
     * value is 2 + 2^-497, which rounds to 2.0 (glibc-confirmed) */
    mk("0x1.", 500, "8p1");
    d = strtod(buf, &end);
    if (d != 2.0) return 5;
    if (end != buf + strlen(buf)) return 6;

    /* wide char: wcstod goes through the same conversion */
    {
        wchar_t w[5200];
        wchar_t *wend;
        size_t i, n = 0;
        w[n++] = L'2'; w[n++] = L'.';
        for (i = 0; i < 5000; i++) w[n++] = L'0';
        w[n++] = L'5'; w[n] = 0;
        d = wcstod(w, &wend);
        if (d != 2.0) return 7; /* 2 + 5e-5001 rounds to 2.0 */
        if (wend != w + n) return 8;
    }

    /* no conversion at all: endptr = nptr */
    strcpy(buf, ".x");
    end = 0;
    d = strtod(buf, &end);
    if (d != 0.0 || end != buf) return 9;

    printf("cap_endptr ok\n");
    return 0;
}
