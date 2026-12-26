// FEATURES: lang.func.definition
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

int add(int a, int b) { return a + b; }

int main(void) {
    printf("%d\n", add(20, 22));
    return 0;
}
