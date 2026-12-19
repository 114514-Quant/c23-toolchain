// FEATURES: lang.diag.format
// MODE: compile
// CFLAGS: -Wall
// DIAG: warning: .* \[-Wformat
// The %d conversion does not match the double argument (-Wformat is
// enabled by -Wall); the compile still succeeds.
#include <stdio.h>
int main(void) { printf("%d\n", 1.5); return 0; }
