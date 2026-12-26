// auxiliary TU A: priority 101 and an unprioritised constructor
#include <stdio.h>
__attribute__((constructor(101))) static void a101(void) { puts("a101"); }
__attribute__((constructor)) static void aplain(void) { puts("aplain"); }
