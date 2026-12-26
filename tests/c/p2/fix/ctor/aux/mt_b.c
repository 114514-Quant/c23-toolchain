// constructor in a third translation unit
#include <stdio.h>
__attribute__((constructor)) static void ctor_b(void) { puts("ctor-b"); }
int b_val = 11;
