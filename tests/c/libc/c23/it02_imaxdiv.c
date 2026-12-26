// FEATURES: libc.inttypes.imaxdiv libc.inttypes.imaxdiv_t
// MODE: run
// EXIT: 0
// C division truncates toward zero: the remainder has the sign of the quotient.
#include <inttypes.h>

int main(void) {
    imaxdiv_t d = imaxdiv(7, 2);
    if (d.quot != 3 || d.rem != 1) return 1;
    d = imaxdiv(-7, 2);
    if (d.quot != -3 || d.rem != -1) return 2;
    d = imaxdiv(7, -2);
    if (d.quot != -3 || d.rem != 1) return 3;
    d = imaxdiv(-7, -2);
    if (d.quot != 3 || d.rem != -1) return 4;
    d = imaxdiv(0, 5);
    if (d.quot != 0 || d.rem != 0) return 5;
    d = imaxdiv((intmax_t)9223372036854775807, 1);
    if (d.quot != (intmax_t)9223372036854775807 || d.rem != 0) return 6;
    return 0;
}
