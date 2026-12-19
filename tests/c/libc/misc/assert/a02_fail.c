// FEATURES: libc.assert.assert
// EXIT: -6
// ORACLE: any
#include <assert.h>

/* assert(0) must terminate the process via abort(), i.e. by SIGABRT (the runner reports -6).
   The diagnostic itself goes to stderr and is not checked. */
int main(void) {
    assert(0);
    return 1;                         /* must not be reached */
}
