// FEATURES: libc.assert.assert
// MODE: run
// EXIT: 0
#include <assert.h>

/* C23 made static_assert a keyword; assert.h must not define it as a macro
   (C23 7.2p2). The _Static_assert spelling stays valid. */
_Static_assert(1 + 1 == 2, "arithmetic");
_Static_assert(sizeof(char) == 1, "char is one byte");

#ifdef static_assert
#error "assert.h must not define static_assert as a macro"
#endif

int main(void) {
    return 0;
}
