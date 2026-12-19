// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%x' expects argument of type 'unsigned int', but argument 2 has type 'double'
#include <stdio.h>

int main(void) { printf("%x", 1.5); return 0; }
