// FEATURES: libc.stdlib_posix.rand_r
// MODE: run
// EXIT: 0
// ORACLE: gcc
// rand_r must reproduce glibc's reentrant generator exactly: each call
// runs three LCG steps (x = x*1103515245 + 12345 mod 2^32) and combines
// the three quotients x/65536 into an 11+10+10-bit result; the final
// state is written back to *seedp.  Reference values measured with
// gcc 13 + glibc 2.39 for seeds 1, 12345 and 0 (glibc does not replace
// a zero seed).
#include <stdlib.h>

extern int rand_r(unsigned *); /* declared by <stdlib.h> under _DEFAULT_SOURCE */

static const int want1[10] = {
    476707713, 1186278907, 505671508, 2137716191, 936145377,
    1215825599, 589265238, 924859463, 1182112391, 899065992
};

static const int want12345[10] = {
    1036784229, 1520991917, 1373464794, 2119610907, 1642691859,
    1728702316, 1339048959, 564051296, 567546540, 1799910914
};

static const int want0[10] = {
    1012484, 1716955679, 1792309082, 229610924, 1639479903,
    1362739833, 918811664, 2146985903, 1443394820, 717935133
};

int main(void) {
  unsigned s = 1;
  for (int i = 0; i < 10; i++)
    if (rand_r(&s) != want1[i]) return 1;
  s = 12345;
  for (int i = 0; i < 10; i++)
    if (rand_r(&s) != want12345[i]) return 2;
  s = 0;
  for (int i = 0; i < 10; i++)
    if (rand_r(&s) != want0[i]) return 3;
  return 0;
}
