// FEATURES: lang.decl.storage-extern
// MODE: run
// ORACLE: clang
// EXIT: 0
// Block-scope extern declaration refers to the file-scope object.
#include <stdio.h>

int x = 7;

int main(void) {
    {
        extern int x;
        printf("%d\n", x);
    }
    return 0;
}
