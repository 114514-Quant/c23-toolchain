// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%w32d' expects argument of type 'int', but argument 2 has type 'long int'
#include <stdio.h>

int main(void) { long l = 1; printf("%w32d", l); return 0; }
