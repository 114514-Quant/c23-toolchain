// FEATURES: libc.string.memcpy
// ORACLE: any
#include <string.h>

struct P { int x; int y; };

int main(void) {
    int a[4] = {1, 2, 3, 4};
    int b[4] = {0, 0, 0, 0};
    struct P p = {3, 4};
    struct P q = {0, 0};

    memcpy(b, a, sizeof a);
    if (b[0] != 1 || b[1] != 2 || b[2] != 3 || b[3] != 4) return 1;
    memcpy(&q, &p, sizeof p);
    if (q.x != 3 || q.y != 4) return 2;
    return 0;
}
