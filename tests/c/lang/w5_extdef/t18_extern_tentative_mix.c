// FEATURES: lang.decl.tentative lang.decl.storage-extern
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

extern int x;
int x;

int main(void) {
    printf("%d\n", x);
    return 0;
}
