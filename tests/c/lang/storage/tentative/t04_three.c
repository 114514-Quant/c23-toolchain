// FEATURES: lang.decl.tentative
// Three tentative declarations, then a definition with an initializer.
#include <stdio.h>
int t;
int t;
int t = 7;
int main(void) { printf("%d\n", t); return 0; }
