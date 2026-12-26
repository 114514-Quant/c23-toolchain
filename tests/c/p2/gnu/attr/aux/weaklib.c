#include <stdio.h>
__attribute__((weak)) int wv = 1;
int get_weak(void) { return wv; }
