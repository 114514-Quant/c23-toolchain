// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%x' expects argument of type 'unsigned int \*', but argument 2 has type 'long int \*'
#include <stdio.h>

int main(void) { long l; scanf("%x", &l); return 0; }
