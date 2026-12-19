// FEATURES: lang.decl.tentative
// A definition with an initializer followed by a tentative definition.
#include <stdio.h>
int t = 6;
int t;
int main(void) { printf("%d\n", t); return 0; }
