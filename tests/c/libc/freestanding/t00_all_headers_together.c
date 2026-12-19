// FEATURES: libc.stddef.size_t libc.stdint.int64_t libc.stdbool.bool libc.float.FLT_RADIX libc.stdarg.va_list libc.limits.CHAR_BIT libc.stdalign.__alignas_is_defined_or_keywords libc.stdnoreturn.noreturn libc.iso646.and
// MODE: run
/* Every freestanding header can be included twice (include guards) and used
   together in one translation unit. */
#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#include <stdbool.h>
#include <stdalign.h>
#include <stdnoreturn.h>
#include <iso646.h>
#include <float.h>
#include <stdarg.h>

#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#include <stdbool.h>
#include <stdalign.h>
#include <stdnoreturn.h>
#include <iso646.h>
#include <float.h>
#include <stdarg.h>

static int vcount(int n, ...) {
  va_list ap;
  va_start(ap, n);
  int c = 0;
  for (int i = 0; i < n; i++) if (va_arg(ap, int) > 0) c++;
  va_end(ap);
  return c;
}

int main(void) {
  size_t n = sizeof(long);
  ptrdiff_t d = &n - &n;
  int64_t big = INT64_MAX;
  bool ok = CHAR_BIT == 8 and FLT_RADIX == 2;
  if (n != 8) return 1;
  if (d != 0) return 2;
  if (big != 9223372036854775807L) return 3;
  if (not ok) return 4;
  if (alignof(double) != 8) return 5;
  if (vcount(3, 1, -1, 2) != 2) return 6;
  return 0;
}
