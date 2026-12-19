// FEATURES: lang.decl.tentative
// MODE: run
// ORACLE: clang
// EXIT: 0
// Definition may follow a tentative definition of the same identifier.
#include <stdio.h>

int x = 7;
int x;

int main(void) {
    printf("%d\n", x);
    return 0;
}
