// FEATURES: lang.decl.storage-static lang.decl.tentative
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

static int x;
static int y = 3;

int main(void) {
    printf("%d %d\n", x, y);
    return 0;
}
