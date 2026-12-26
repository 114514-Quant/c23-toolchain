// FEATURES: libc.limits.BITINT_MAXWIDTH libc.limits.MB_LEN_MAX lang.type.bitint
// MODE: run
// ORACLE: none
/* Pins this implementation's own values: BITINT_MAXWIDTH is 65535 (docs/DESIGN.md
   §2) and MB_LEN_MAX is 4 (UTF-8 only).  gcc/glibc use 65535/16, so the gcc
   oracle cannot validate this file; verified by hand against the design. */
#include <limits.h>

int main(void) {
  if (BITINT_MAXWIDTH != 65535) return 1;
  if (MB_LEN_MAX != 4) return 2;
  /* BITINT_MAXWIDTH is at least ULLONG_WIDTH per C23 §5.2.5.3.2. */
  if (BITINT_MAXWIDTH < ULLONG_WIDTH) return 3;
  /* _BitInt(N) is supported up to BITINT_MAXWIDTH. */
  if (sizeof(_BitInt(BITINT_MAXWIDTH)) != 8192) return 4;
  return 0;
}
