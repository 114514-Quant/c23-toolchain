// FEATURES: libc.stdalign.__alignas_is_defined_or_keywords lang.decl.alignof
// MODE: run
#include <stdalign.h>

int main(void) {
  if (__alignas_is_defined != 1) return 1;
  if (__alignof_is_defined != 1) return 2;
  /* alignof gives the fundamental alignments of the ABI. */
  if (alignof(char) != 1) return 3;
  if (alignof(short) != 2) return 4;
  if (alignof(int) != 4) return 5;
  if (alignof(long) != 8) return 6;
  if (alignof(long long) != 8) return 7;
  if (alignof(float) != 4) return 8;
  if (alignof(double) != 8) return 9;
  if (alignof(long double) != 16) return 10;
  if (alignof(void *) != 8) return 11;
  struct Packed { char c; };
  if (alignof(struct Packed) != 1) return 12;
  struct D { char c; double d; };
  if (alignof(struct D) != 8) return 13;
  /* alignof is a constant expression. */
  static int check[alignof(struct D)];
  if (sizeof(check) / sizeof(check[0]) != 8) return 14;
  return 0;
}
