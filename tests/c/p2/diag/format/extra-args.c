// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: too many arguments for format \[-Wformat-extra-args\]
#include <stdio.h>

int main(void) { printf("ok %d\n", 1, 2); return 0; }
