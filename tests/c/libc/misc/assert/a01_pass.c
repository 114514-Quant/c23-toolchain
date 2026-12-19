// FEATURES: libc.assert.assert
// EXIT: 0
// ORACLE: any
#include <assert.h>

int main(void) {
    int i = 0;
    assert(1);
    assert(i == 0);
    assert(++i);                       /* controlling expression evaluated exactly once */
    if (i != 1) return 1;
    assert(i == 1);
    return 0;
}
