// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%d' expects argument of type 'int \*', but argument 2 has type 'int'
#include <stdio.h>

int main(void) { int i; scanf("%d", i); return 0; }
