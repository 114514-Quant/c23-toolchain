// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -Wformat-nonliteral
// DIAG: format not a string literal, argument types not checked \[-Wformat-nonliteral\]
#include <stdio.h>

int main(void) { char buf[8]; printf(buf, 1); return 0; }
