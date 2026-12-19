// FEATURES: lang.diag.format
// MODE: compile
// CFLAGS: -Wall
// DIAG: warning: .* \[-Wformat-extra-args\]
// More arguments than the format string consumes (-Wformat is enabled by
// -Wall); the compile still succeeds.
#include <stdio.h>
int main(void) { printf("ok\n", 1); return 0; }
