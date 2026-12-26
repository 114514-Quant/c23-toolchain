// FEATURES: libc.inttypes.strtoimax
// MODE: run
// EXIT: 0
// C23 7.8.1.4: base 16 accepts an optional 0x/0X prefix; a prefix not followed
// by a hex digit leaves the subject sequence at the leading 0.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  char *e;
  { intmax_t r_ = strtoimax("0x10", &e, 16); printf("%" PRIdMAX " [%s]\n", r_, e); }
  { intmax_t r_ = strtoimax("0X10", &e, 16); printf("%" PRIdMAX " [%s]\n", r_, e); }
  { intmax_t r_ = strtoimax("0x", &e, 16); printf("%" PRIdMAX " [%s]\n", r_, e); }
  printf("%" PRIdMAX "\n", strtoimax("ff", &e, 16));
  { intmax_t r_ = strtoimax("12", &e, 2); printf("%" PRIdMAX " [%s]\n", r_, e); }
  return 0;
}
