// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -Wformat-security
// DIAG: format not a string literal and no format arguments \[-Wformat-security\]
#include <stdio.h>

int main(void) { char buf[8]; printf(buf); return 0; }
