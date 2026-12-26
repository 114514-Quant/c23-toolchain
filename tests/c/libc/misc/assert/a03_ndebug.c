// FEATURES: libc.assert.assert
// EXIT: 0
// ORACLE: any
#define NDEBUG
#include <assert.h>

static int side = 0;

int main(void) {
    assert(++side);                   /* NDEBUG: no-op, side stays 0 */
    assert(0);                        /* NDEBUG: no-op */
    if (side != 0) return 1;

#undef NDEBUG
#include <assert.h>                   /* re-include: assert is active again */
    assert(side == 0);                /* passes */
    return side == 0 ? 0 : 2;
}
