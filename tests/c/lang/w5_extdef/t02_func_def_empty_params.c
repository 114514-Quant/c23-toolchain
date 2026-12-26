// FEATURES: lang.func.definition lang.decl.function-declarator
// MODE: run
// ORACLE: clang
// EXIT: 0
// C23: f() in a definition is f(void)
#include <stdio.h>

int five() { return 5; }
int four() { return 4; }

int main(void) {
    printf("%d\n", five() + four());
    return 0;
}
