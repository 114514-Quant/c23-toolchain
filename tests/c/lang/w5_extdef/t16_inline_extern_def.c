// FEATURES: lang.decl.inline
// MODE: run
// ORACLE: clang
// EXIT: 0
// C99-style inline function with an external definition supplied
// by the extern redeclaration in the same TU.
#include <stdio.h>

inline int f(int x) { return x + 1; }
extern int f(int x);

int main(void) {
    printf("%d\n", f(41));
    return 0;
}
