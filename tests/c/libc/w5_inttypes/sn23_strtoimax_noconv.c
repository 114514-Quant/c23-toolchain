// FEATURES: libc.inttypes.strtoimax
// MODE: run
// EXIT: 0
// C23 7.8.1.4: if no conversion could be performed, zero is returned and
// nptr (the whole string, sign included) is stored in *endptr.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  const char *s;
  char *e;
  s = "xyz";
  { intmax_t r_ = strtoimax(s, &e, 10); printf("%" PRIdMAX " %d\n", r_, e == s); }
  s = "";
  { intmax_t r_ = strtoimax(s, &e, 10); printf("%" PRIdMAX " %d\n", r_, e == s); }
  s = "  ";
  { intmax_t r_ = strtoimax(s, &e, 10); printf("%" PRIdMAX " %d\n", r_, e == s); }
  s = "+";
  { intmax_t r_ = strtoimax(s, &e, 10); printf("%" PRIdMAX " %d\n", r_, e == s); }
  s = "0xG";
  { intmax_t r_ = strtoimax(s, &e, 0); printf("%" PRIdMAX " [%s]\n", r_, e); }
  return 0;
}
