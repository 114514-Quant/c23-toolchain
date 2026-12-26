// constructor in a second translation unit
#include <stdio.h>
__attribute__((constructor)) static void ctor_a(void) { puts("ctor-a"); }
int a_val = 7;
