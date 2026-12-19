// FEATURES: lang.decl.tentative lang.decl.storage-static
// Tentative definitions with internal linkage.
#include <stdio.h>
static int s;
static int s;
static int u;
static int u = 3;
int main(void) { printf("%d %d\n", s, u); return 0; }
