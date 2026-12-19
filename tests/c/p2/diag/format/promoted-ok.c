// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
#include <stdio.h>

int main(void) { printf("%hhu %hd %hx %lu %c\n", 1u, 2, 3u, 4ul, 'x'); return 0; }
