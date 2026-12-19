// FEATURES: lang.decl.tentative
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

int x;   /* tentative: zero-initialized */
int y = 2;

int main(void) {
    printf("%d %d\n", x, y);
    return 0;
}
