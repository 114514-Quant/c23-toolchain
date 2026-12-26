// FEATURES: lang.decl.inline lang.decl.storage-static
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

static inline int sq(int x) { return x * x; }

int main(void) {
    printf("%d\n", sq(7));
    return 0;
}
