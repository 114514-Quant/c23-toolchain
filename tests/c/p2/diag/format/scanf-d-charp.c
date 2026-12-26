// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%d' expects argument of type 'int \*', but argument 2 has type 'char \*'
#include <stdio.h>

int main(void) { char c; scanf("%d", &c); return 0; }
