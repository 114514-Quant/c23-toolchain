// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%hhd' expects argument of type 'int', but argument 2 has type 'double'
#include <stdio.h>

int main(void) { printf("%hhd", 1.5); return 0; }
