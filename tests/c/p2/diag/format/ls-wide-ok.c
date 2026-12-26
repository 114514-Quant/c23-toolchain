// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
#include <stdio.h>

int main(void) { int *w = 0; printf("%ls\n", w); return 0; }
