// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: zero-length printf format string \[-Wformat-zero-length\]
#include <stdio.h>

int main(void) { printf(""); return 0; }
