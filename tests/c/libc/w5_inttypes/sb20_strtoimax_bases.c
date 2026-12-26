// FEATURES: libc.inttypes.strtoimax
// MODE: run
// EXIT: 0
// C23 7.8.1.4: strtoimax with explicit bases 2, 8, 16, 36 and auto-detect 0.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  char *e;
  printf("%" PRIdMAX "\n", strtoimax("1010", &e, 2));
  printf("%" PRIdMAX "\n", strtoimax("777", &e, 8));
  { intmax_t r_ = strtoimax("0x1fZ", &e, 16); printf("%" PRIdMAX " [%s]\n", r_, e); }
  printf("%" PRIdMAX "\n", strtoimax("0x1f", &e, 0));
  printf("%" PRIdMAX "\n", strtoimax("017", &e, 0));
  printf("%" PRIdMAX "\n", strtoimax("zz", &e, 36));
  printf("%" PRIdMAX "\n", strtoimax("10", &e, 36));
  return 0;
}
