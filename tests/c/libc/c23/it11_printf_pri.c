// FEATURES: libc.inttypes.PRId32 libc.inttypes.PRId64 libc.inttypes.PRIdMAX libc.inttypes.PRIu8 libc.inttypes.PRIi16 libc.inttypes.PRIX64 libc.inttypes.PRIb32 libc.inttypes.PRIdPTR libc.stdio.snprintf
// MODE: run
// EXIT: 0
// The PRI* macros compose with "%" into format strings for the printf family.
#include <inttypes.h>
#include <stdio.h>

static int eq(const char *s, const char *t) {
    while (*s && *s == *t) { s++; t++; }
    return *s == *t;
}

int main(void) {
    char buf[64];

    int32_t v32 = -12345;
    snprintf(buf, sizeof buf, "%" PRId32, v32);
    if (!eq(buf, "-12345")) return 1;

    int64_t v64 = 9223372036854775807;
    snprintf(buf, sizeof buf, "%" PRId64, v64);
    if (!eq(buf, "9223372036854775807")) return 2;

    intmax_t vm = -9223372036854775807;
    snprintf(buf, sizeof buf, "%" PRIdMAX, vm);
    if (!eq(buf, "-9223372036854775807")) return 3;

    uint8_t v8 = 200;
    snprintf(buf, sizeof buf, "%" PRIu8, v8);
    if (!eq(buf, "200")) return 4;

    int16_t v16 = -1;
    snprintf(buf, sizeof buf, "%" PRIi16, v16);
    if (!eq(buf, "-1")) return 5;

    uint64_t x64 = 255;
    snprintf(buf, sizeof buf, "%" PRIX64, x64);
    if (!eq(buf, "FF")) return 6;

    uint32_t b32 = 5;
    snprintf(buf, sizeof buf, "%" PRIb32, b32);
    if (!eq(buf, "101")) return 7;

    uintmax_t um = 18446744073709551615u;
    snprintf(buf, sizeof buf, "%" PRIuMAX, um);
    if (!eq(buf, "18446744073709551615")) return 8;

    snprintf(buf, sizeof buf, "%" PRIdPTR, (intptr_t)42);
    if (!eq(buf, "42")) return 9;
    return 0;
}
