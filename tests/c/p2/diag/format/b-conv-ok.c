// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
#include <stdio.h>

int main(void) { printf("%b\n", 5u); return 0; }
