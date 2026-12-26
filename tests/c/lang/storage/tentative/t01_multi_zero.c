// FEATURES: lang.decl.tentative
// Two tentative definitions of one object; no initializer means zero.
#include <stdio.h>
int t;
int t;
int main(void) { printf("%d\n", t); t = 4; printf("%d\n", t); return 0; }
