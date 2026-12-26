// auxiliary TU B: priority 150 and an unprioritised constructor
#include <stdio.h>
__attribute__((constructor(150))) static void b150(void) { puts("b150"); }
__attribute__((constructor)) static void bplain(void) { puts("bplain"); }
