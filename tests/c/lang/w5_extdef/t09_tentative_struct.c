// FEATURES: lang.decl.tentative
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

struct S { int a; int b; };
struct S s;
struct S s;

int main(void) {
    printf("%d %d\n", s.a, s.b);
    return 0;
}
