// FEATURES: libc.inttypes.strtoumax
// MODE: run
// EXIT: 0
// C23 7.8.1.5: strtoumax overflow returns UINTMAX_MAX with errno = ERANGE;
// -18446744073709551615 negates to 1 without overflow.
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  char *e;
  uintmax_t v;
  errno = 0;
  v = strtoumax("18446744073709551616", &e, 10);
  printf("%" PRIuMAX " %d\n", v, errno == ERANGE);
  errno = 0;
  v = strtoumax("-18446744073709551615", &e, 10);
  printf("%" PRIuMAX " %d\n", v, errno == ERANGE);
  errno = 0;
  v = strtoumax("99999999999999999999999999", &e, 10);
  printf("%" PRIuMAX " %d\n", v, errno == ERANGE);
  return 0;
}
