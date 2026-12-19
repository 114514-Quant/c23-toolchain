// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -Wno-format
// NODIAG: warning:
#include <stdio.h>

int main(void) { long l = 1; printf("%d", l); return 0; }
