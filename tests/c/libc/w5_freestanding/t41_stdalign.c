// FEATURES: libc.stdalign.__alignas_is_defined_or_keywords
// MODE: run
// C23 <stdalign.h>
// C23 <stdalign.h>: alignas/alignof are keywords; the header keeps the
// __align*_is_defined markers.
#include <stdalign.h>
#include <stddef.h>

struct Aligned { char c; alignas(16) long long l; };

int main(void) {
  if (alignof(char) != 1) return 1;
  if (alignof(short) != 2) return 2;
  if (alignof(int) != 4) return 3;
  if (alignof(long) != 8) return 4;
  if (alignof(void *) != 8) return 5;
  if (alignof(double) != 8) return 6;
  if (alignof(long double) != 16) return 7;
  if (_Alignof(max_align_t) != 16) return 8;
  if (sizeof(struct Aligned) != 32) return 9;
  if (_Alignof(struct Aligned) != 16) return 10;
  if (__alignas_is_defined != 1) return 11;
  if (__alignof_is_defined != 1) return 12;
  return 0;
}
