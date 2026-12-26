/* Long hexadecimal inputs: hex digits beyond the internal 500-digit cap are
 * dropped only after the binary exponent is compensated by 4 bits per
 * dropped digit, so the converted value stays exact (ELEC-789 / Lua
 * math.lua: tonumber("0x3." .. rep("0",1000)) used to lose 16^499). */
// FEATURES: libc.stdlib.strtod libc.stdlib.strtof libc.stdlib.strtold
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>

static char buf[8200];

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
    memcpy(&u, &ld, 16);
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

    /* "0x3." + 1000*'0' == 3.0 (the Lua 5.4.7 math.lua case) */
    {
        char s[1100];
        strcpy(s, "0x3.");
        memset(s + 4, '0', 1000);
        s[1004] = 0;
        d = strtod(s, 0);
        CHK("h1d", d64(d), 0x4008000000000000ULL); /* 3.0 */
        f = strtof(s, 0);
        CHK("h1f", f32(f), 0x40400000U);           /* 3.0f */
        ld = strtold(s, 0);
        ld80(ld, &sig, &se);
        CHK("h1l", sig, 0xC000000000000000ULL);    /* 3.0L: 1.8 * 2^1 */
        CHK("h1le", se, 0x4000);
    }

    /* "0x" + 1000*'0' + "a" == 10.0 (leading zeros must not eat the cap) */
    {
        char s[1100];
        strcpy(s, "0x");
        memset(s + 2, '0', 1000);
        s[1002] = 'a';
        s[1003] = 0;
        d = strtod(s, 0);
        CHK("h2d", d64(d), 0x4024000000000000ULL); /* 10.0 */
    }

    /* significant digits past the cap keep their place value:
     * "0x1." + 600*'0' + "1" == 1.0 + 16^-601 -> 1.0 */
    mk("0x1.", 600, "1");
    d = strtod(buf, 0);
    CHK("h3", d64(d), 0x3ff0000000000000ULL);

    /* dropped nonzero digit acts as a sticky bit above the tie:
     * 0x1.fffffffffffff8p0 is the tie between 2-2^-52 and 2.0; a dropped
     * '1' 601 hex digits down makes the value strictly larger -> 2.0 */
    strcpy(buf, "0x1.fffffffffffff8");
    memset(buf + 18, '0', 600);
    strcpy(buf + 618, "1");
    CHK("h4", d64(strtod(buf, 0)), 0x4000000000000000ULL);

    /* same shape one ulp below 2.0: without the tail the tie 1+2^-53
     * rounds to even (1.0); the dropped '1' pushes it to 1+2^-52 */
    strcpy(buf, "0x1.00000000000008");
    memset(buf + 18, '0', 600);
    strcpy(buf + 618, "1");
    CHK("h5", d64(strtod(buf, 0)), 0x3ff0000000000001ULL);
    /* without the tail it is exactly the tie -> round to even -> 1.0 */
    CHK("h6", d64(strtod("0x1.00000000000008p0", 0)), 0x3ff0000000000000ULL);

    if (fails) { printf("%d failures\n", fails); return 1; }
    printf("cap_hex_long ok\n");
    return 0;
}
