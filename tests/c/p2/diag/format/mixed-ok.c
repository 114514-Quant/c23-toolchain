// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
#include <stdio.h>

int main(void) { printf("%d %s %c %p %%\n", 1, "x", 'c', (void *)0); return 0; }
