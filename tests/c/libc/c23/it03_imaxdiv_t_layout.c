// FEATURES: libc.inttypes.imaxdiv_t
// MODE: run
// EXIT: 0
// imaxdiv_t is a struct with the two intmax_t members quot and rem.
#include <inttypes.h>

int main(void) {
    imaxdiv_t d;
    d.quot = 1;
    d.rem = 2;
    if (d.quot != 1 || d.rem != 2) return 1;
    if (sizeof(d.quot) != 8 || sizeof(d.rem) != 8) return 2;
    if (sizeof(imaxdiv_t) != 16) return 3;
    return 0;
}
