// FEATURES: lang.decl.tentative
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

int x;
int x;
int x = 5;

int main(void) {
    printf("%d\n", x);
    return 0;
}
