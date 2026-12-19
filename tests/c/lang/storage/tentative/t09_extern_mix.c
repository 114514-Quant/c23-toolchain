// FEATURES: lang.decl.tentative lang.decl.storage-extern
// extern declarations mixed with tentative definitions, both orders.
#include <stdio.h>
extern int e;
int e;
int f;
extern int f;
int main(void) { printf("%d %d\n", e, f); return 0; }
