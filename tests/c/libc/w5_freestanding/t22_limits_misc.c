// FEATURES: libc.limits.BITINT_MAXWIDTH libc.limits.MB_LEN_MAX
// MODE: run
// ORACLE: none
// C23 7.10p2: BITINT_MAXWIDTH in <limits.h> — implementation-defined, our
// target allows _BitInt up to 65535.  C23 5.2.9.2p4: MB_LEN_MAX is
// implementation-defined (UTF-8 needs 4; glibc uses 16, so the gcc oracle
// would disagree — hence ORACLE: none).
#include <limits.h>

int main(void) {
  if (BITINT_MAXWIDTH != 65535) return 1;
  if (BITINT_MAXWIDTH <= 0) return 2;
  if (MB_LEN_MAX != 4) return 3;
  if (MB_LEN_MAX < 1) return 4;
  return 0;
}
