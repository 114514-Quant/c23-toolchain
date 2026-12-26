// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%ld' expects argument of type 'long int', but argument 4 has type 'int'
#include <stdio.h>

int main(void) { char b[8]; int i = 1; snprintf(b, 8, "%ld", i); return 0; }
