// FEATURES: libc.assert.assert
// MODE: run
// EXIT: 0
#define NDEBUG
#include <assert.h>

/* with NDEBUG the assert macro is a no-op that does not evaluate its
   expression (C23 7.2p1). */
static int calls = 0;

static int probe(void) { calls++; return 0; }

int main(void) {
    assert(probe());
    if (calls != 0) return 1;
    return 0;
}
