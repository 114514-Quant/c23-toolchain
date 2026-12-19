#include <stdio.h>
// FEATURES: pp.if pp.obj-macro
// ORACLE: any
#if 0
#define SKIPPED_DEF 1
#endif
#if 1
#define KEPT_DEF 1
#endif
#if !defined(SKIPPED_DEF) && defined(KEPT_DEF)
int main(void) { printf("ok\n"); return 0; }
#else
int main(void) { printf("bad\n"); return 0; }
#endif
