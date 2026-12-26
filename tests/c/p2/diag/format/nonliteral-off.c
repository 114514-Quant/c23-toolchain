// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// NODIAG: not a string literal
#include <stdio.h>

int main(void) { char buf[8]; printf(buf, 1); return 0; }
