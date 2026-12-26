// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%s' expects argument of type 'char \*', but argument 2 has type 'int'
#include <stdio.h>

int main(void) { printf("%s", 42); return 0; }
