// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%u' expects argument of type 'unsigned int', but argument 2 has type 'int \*'
#include <stdio.h>

int main(void) { int *p = 0; printf("%u", p); return 0; }
