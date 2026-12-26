// FEATURES: pp.if pp.nesting
// ORACLE: any
#if 0
#include "aux/definitely_missing_xyz.h"
#endif
#include <stdio.h>
int main(void) { printf("survived\n"); return 0; }
