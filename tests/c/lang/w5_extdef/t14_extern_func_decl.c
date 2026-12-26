// FEATURES: lang.decl.storage-extern lang.func.definition
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

extern int f(int);
int f(int x) { return x * 2; }

int main(void) {
    printf("%d\n", f(21));
    return 0;
}
