// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%p' expects argument of type 'void \*', but argument 2 has type 'int'
#include <stdio.h>

int main(void) { printf("%p", 42); return 0; }
