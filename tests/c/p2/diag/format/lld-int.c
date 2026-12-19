// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%lld' expects argument of type 'long long int', but argument 2 has type 'int'
#include <stdio.h>

int main(void) { printf("%lld", 1); return 0; }
