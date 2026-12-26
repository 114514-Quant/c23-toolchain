// FEATURES: libc.inttypes.strtoimax
// MODE: run
// EXIT: 0
// C23 7.8.1.4: strtoimax decimal conversion, endptr past the last digit used.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  char *e;
  intmax_t v;
  v = strtoimax("  -123abc", &e, 10);
  printf("%" PRIdMAX " [%s]\n", v, e);
  v = strtoimax("+7", &e, 10);
  printf("%" PRIdMAX " [%s]\n", v, e);
  v = strtoimax("2147483647", &e, 10);
  printf("%" PRIdMAX " [%s]\n", v, e);
  v = strtoimax("9223372036854775807", &e, 10);
  printf("%" PRIdMAX " [%s]\n", v, e);
  v = strtoimax("-9223372036854775808", &e, 10);
  printf("%" PRIdMAX " [%s]\n", v, e);
  return 0;
}
