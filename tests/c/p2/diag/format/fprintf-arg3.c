// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%ld' expects argument of type 'long int', but argument 3 has type 'int'
#include <stdio.h>

int main(void) { int i = 0; void *f = 0; fprintf(f, "%ld", i); return 0; }
