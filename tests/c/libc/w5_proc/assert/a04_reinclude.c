// FEATURES: libc.assert.assert
// MODE: run
// EXIT: 0
#define NDEBUG
#include <assert.h>

static int side = 0;

int main(void) {
    assert(0);                      /* NDEBUG: no-op */
    assert(++side);
    if (side != 0) return 1;

#undef NDEBUG
#include <assert.h>                 /* re-include: assert is active again */
    assert(side == 0);
    assert(++side);
    if (side != 1) return 2;
    return 0;
}
