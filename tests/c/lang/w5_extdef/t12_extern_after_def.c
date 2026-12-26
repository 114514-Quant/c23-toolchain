// FEATURES: lang.decl.storage-extern lang.decl.tentative
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

int x = 7;
extern int x;

int main(void) {
    printf("%d\n", x);
    return 0;
}
