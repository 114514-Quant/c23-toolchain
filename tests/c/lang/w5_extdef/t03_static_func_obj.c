// FEATURES: lang.decl.storage-static lang.func.definition
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

static int base = 20;
static int twice(int x) { return 2 * x; }

int main(void) {
    printf("%d\n", twice(base) + 2);
    return 0;
}
