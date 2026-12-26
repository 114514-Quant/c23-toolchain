// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%d' expects a matching 'int' argument \[-Wformat=?\]
#include <stdio.h>

int main(void) { printf("%d%d", 1); return 0; }
