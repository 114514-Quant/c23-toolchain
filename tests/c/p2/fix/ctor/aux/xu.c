// c10 aux: externally visible constructor + helper.
#include <stdio.h>
void xu_helper(void) { puts("helper"); }
__attribute__((constructor)) void xctor(void) { puts("xctor"); }
