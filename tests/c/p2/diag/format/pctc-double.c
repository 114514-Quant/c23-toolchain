// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%c' expects argument of type 'int', but argument 2 has type 'double'
#include <stdio.h>

int main(void) { printf("%c", 1.5); return 0; }
