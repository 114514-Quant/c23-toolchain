/* Long decimal inputs: digits beyond the internal 5000-digit cap are
 * dropped only after the decimal exponent is compensated by one position
 * per dropped digit, so the converted value stays exact (ELEC-789). */
// FEATURES: libc.stdlib.strtod libc.stdlib.strtof libc.stdlib.strtold
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static char buf[8200];

/* head + zeros*'0' + tail */
static void mk(const char *head, long zeros, const char *tail) {
    size_t n = 0;
    const char *s;
    for (s = head; *s; s++) buf[n++] = *s;
    while (zeros-- > 0) buf[n++] = '0';
    for (s = tail; *s; s++) buf[n++] = *s;
    buf[n] = 0;
}

static uint64_t d64(double d) { uint64_t u; memcpy(&u, &d, 8); return u; }
static uint32_t f32(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static void ld80(long double ld, uint64_t *sig, uint16_t *se) {
    struct { uint64_t sig; uint16_t se; uint16_t pad[3]; } u;
    memset(&u, 0, sizeof u);
    memcpy(&u, &ld, sizeof u);
    *sig = u.sig; *se = u.se;
}

static int fails = 0;
#define CHK(tag, got, want) \
    do { if ((uint64_t)(got) != (uint64_t)(want)) { \
             printf("FAIL %s got %" PRIx64 " want %" PRIx64 "\n", tag, \
                    (uint64_t)(got), (uint64_t)(want)); \
             fails++; } } while (0)

int main(void) {
    double d; float f; long double ld;
    uint64_t sig; uint16_t se;

    /* "1." + 5000*'0' + "1" == 1.0 (used to give 0.01: the exponent was
     * not compensated for the two dropped digits) */
    {
        char *s = buf;
        size_t n = 0;
        s[n++] = '1'; s[n++] = '.';
        memset(s + n, '0', 5000); n += 5000;
        s[n++] = '1'; s[n] = 0;
        d = strtod(s, 0);
        CHK("d1d", d64(d), 0x3ff0000000000000ULL); /* 1.0 */
        f = strtof(s, 0);
        CHK("d1f", f32(f), 0x3f800000U);           /* 1.0f */
        ld = strtold(s, 0);
        ld80(ld, &sig, &se);
        CHK("d1l", sig, 0x8000000000000000ULL);    /* 1.0L */
        CHK("d1le", se, 0x3fff);
    }

    /* same, negative */
    {
        char *s = buf;
        size_t n = 0;
        s[n++] = '-'; s[n++] = '1'; s[n++] = '.';
        memset(s + n, '0', 5000); n += 5000;
        s[n++] = '1'; s[n] = 0;
        d = strtod(s, 0);
        CHK("d2d", d64(d), 0xbff0000000000000ULL); /* -1.0 */
    }

    /* "1.000...1" with 4999 zeros == 1.0 (used to give 0.1) */
    {
        char *s = buf;
        size_t n = 0;
        s[n++] = '1'; s[n++] = '.';
        memset(s + n, '0', 4999); n += 4999;
        s[n++] = '1'; s[n] = 0;
        d = strtod(s, 0);
        if (d64(d) != 0x3ff0000000000000ULL) return 4;
    }

    /* the dropped tail also carries an exponent: 1.000...1e2 == 100.0 */
    {
        char b[5100];
        size_t n = 0;
        b[n++] = '1'; b[n++] = '.';
        memset(b + n, '0', 5000); n += 5000;
        b[n++] = '1'; strcpy(b + n, "e2");
        d = strtod(b, 0);
        if (d64(d) != 0x4059000000000000ULL) return 5; /* 100.0 */
    }

    if (fails) { printf("%d failures\n", fails); return 1; }
    printf("cap_dec_long ok\n");
    return 0;
}
