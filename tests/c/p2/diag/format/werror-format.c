// FEATURES: lang.diag.format lang.diag.warning
// ORACLE: gcc
// CFLAGS: -Wall -Werror=format
// MODE: compile-fail
// DIAG: error: format '%d' expects argument of type 'int', but argument 2 has type 'long int' \[-Werror=format\]
#include <stdio.h>

int main(void) { long l = 1; printf("%d", l); return 0; }
