// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: unknown conversion type character 'y' in format \[-Wformat=?\]
#include <stdio.h>

int main(void) { printf("%y", 1); return 0; }
