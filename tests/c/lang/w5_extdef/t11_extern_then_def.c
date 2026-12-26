// FEATURES: lang.decl.storage-extern lang.decl.tentative
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

extern int x;
int x = 7;

int main(void) {
    printf("%d\n", x);
    return 0;
}
