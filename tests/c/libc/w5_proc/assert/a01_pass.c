// FEATURES: libc.assert.assert
// MODE: run
// EXIT: 0
#include <assert.h>

int main(void) {
    int side = 0;
    assert(1);
    assert(side == 0);
    assert(++side);                 /* controlling expression evaluated once */
    if (side != 1) return 1;
    assert(side == 1);
    return 0;
}
