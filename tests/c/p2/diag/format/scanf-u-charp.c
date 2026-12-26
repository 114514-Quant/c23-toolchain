// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%u' expects argument of type 'unsigned int \*', but argument 2 has type 'char \*'
#include <stdio.h>

int main(void) { char c; scanf("%u", &c); return 0; }
