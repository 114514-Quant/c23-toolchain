// FEATURES: lang.decl.tentative
// A tentative definition followed by a definition with an initializer.
#include <stdio.h>
int t;
int t = 5;
int main(void) { printf("%d\n", t); return 0; }
