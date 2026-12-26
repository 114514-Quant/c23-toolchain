// FEATURES: pp.if pp.nesting
#include <stdio.h>
int main(void) { printf("ok\n"); return 0; }
#if 0
#include "definitely_missing_xyz.h"
#endif
