// FEATURES: lang.decl.tentative
// Tentative definitions of a pointer and a struct are zero-initialized.
#include <stdio.h>
struct S { int x; int y; };
int *p;
int *p;
struct S s;
struct S s;
int main(void) { printf("%d %d %d\n", p == 0, s.x, s.y); return 0; }
