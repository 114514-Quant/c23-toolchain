// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -Wno-format-extra-args
// NODIAG: warning:
#include <stdio.h>

int main(void) { printf("hi\n", 1); return 0; }
