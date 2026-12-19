// FEATURES: libc.stdlib.strfromd libc.stdlib.strfromf libc.stdlib.strfroml
// MODE: run
// EXIT: 0
// %a with an explicit precision rounds the fraction to that many nibbles,
// half to even, like printf %a; a carry keeps the exponent unchanged.
#include <float.h>
#include <stdlib.h>
#include <string.h>

static char b[64];

int main(void) {
    strfromd(b, sizeof b, "%.1a", 1.96875); /* 0x1.f8p0: half-way, up */
    if (strcmp(b, "0x2.0p+0") != 0) return 1;
    strfromd(b, sizeof b, "%.1a", 1.03125); /* exactly 0x1.08p0 */
    if (strcmp(b, "0x1.0p+0") != 0) return 2;
    strfromd(b, sizeof b, "%.1a", 1.09375); /* 0x1.18p0: half-way, odd */
    if (strcmp("0x1.2p+0", b) != 0) return 3;
    strfromd(b, sizeof b, "%.0a", 1.5); /* 0x1.8p0: half-way, odd */
    if (strcmp("0x2p+0", b) != 0) return 4;
    strfromd(b, sizeof b, "%.0a", 2.5); /* 0x1.4p+1: below half */
    if (strcmp("0x1p+1", b) != 0) return 5;
    strfromd(b, sizeof b, "%.2a", 0x1.f8fp0); /* sticky-less up */
    if (strcmp("0x1.f9p+0", b) != 0) return 6;
    strfromd(b, sizeof b, "%.2a", 0x1.ffffp0); /* carry through */
    if (strcmp("0x2.00p+0", b) != 0) return 7;
    strfromd(b, sizeof b, "%.12a", DBL_MAX); /* carry keeps exponent */
    if (strcmp("0x2.000000000000p+1023", b) != 0) return 8;
    strfromd(b, sizeof b, "%.13a", DBL_MAX); /* exact */
    if (strcmp("0x1.fffffffffffffp+1023", b) != 0) return 9;
    strfromd(b, sizeof b, "%.0a", DBL_MAX);
    if (strcmp("0x2p+1023", b) != 0) return 10;
    strfromd(b, sizeof b, "%a", 0.5); /* minimal digits */
    if (strcmp("0x1p-1", b) != 0) return 11;
    strfromd(b, sizeof b, "%.2a", 0.5); /* zero padding */
    if (strcmp("0x1.00p-1", b) != 0) return 12;
    strfromd(b, sizeof b, "%.a", 1.5); /* "%.a" is precision 0 */
    if (strcmp("0x2p+0", b) != 0) return 13;
    strfromd(b, sizeof b, "%A", 1.5); /* uppercase */
    if (strcmp("0X1.8P+0", b) != 0) return 14;
    strfromf(b, sizeof b, "%.1a", 1.96875f);
    if (strcmp("0x2.0p+0", b) != 0) return 15;
    strfroml(b, sizeof b, "%.1a", 1.96875L);
    if (strcmp("0x2.0p+0", b) != 0) return 16;
    return 0;
}
