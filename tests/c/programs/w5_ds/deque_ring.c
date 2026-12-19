// FEATURES: lang.prog.data-structures lang.decl.array-declarator lang.expr.subscript lang.stmt.for
// MODE: run
// EXIT: 0
// ORACLE: any
/* Ring-buffer double-ended queue plus a sliding-window maximum built on
 * top of a second deque of indices.
 *
 * The ring wraps around a fixed array, grows by doubling when full, and
 * every operation reports the occupancy.  The window sweep reproduces the
 * classic O(n) algorithm and is cross-checked against a naive O(n*k) scan. */
#include <stdio.h>
#include <stdlib.h>

static int *buf;
static unsigned cap, head, tail, count;   /* [head, head+count) */

static void dq_init(unsigned c) {
    buf = malloc(c * sizeof *buf);
    if (!buf)
        exit(1);
    cap = c;
    head = tail = count = 0;
}

static void dq_grow(void) {
    int *nb = malloc((cap * 2u) * sizeof *nb);
    if (!nb)
        exit(1);
    for (unsigned i = 0; i < count; i++)
        nb[i] = buf[(head + i) & (cap - 1u)];
    free(buf);
    buf = nb;
    cap *= 2u;
    head = 0;
    tail = count;
}

static void push_back(int v) {
    if (count == cap)
        dq_grow();
    buf[tail] = v;
    tail = (tail + 1u) & (cap - 1u);
    count++;
}

static void push_front(int v) {
    if (count == cap)
        dq_grow();
    head = (head + cap - 1u) & (cap - 1u);
    buf[head] = v;
    count++;
}

static int pop_front(void) {
    int v = buf[head];
    head = (head + 1u) & (cap - 1u);
    count--;
    return v;
}

static int pop_back(void) {
    tail = (tail + cap - 1u) & (cap - 1u);
    count--;
    return buf[tail];
}

static int dq_get(unsigned i) { return buf[(head + i) & (cap - 1u)]; }

int main(void) {
    dq_init(4);
    static const int seq[14] = {3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5, 8, 9, 7};
    for (int i = 0; i < 14; i++) {
        if (seq[i] & 1)
            push_back(seq[i]);
        else
            push_front(seq[i]);
        printf("i=%2d v=%d size=%u cap=%u\n", i, seq[i], count, cap);
    }
    printf("front=%d back=%d\n", dq_get(0), dq_get(count - 1u));
    printf("mid:");
    for (unsigned i = 0; i < count; i++)
        printf(" %d", dq_get(i));
    printf("\n");

    int removed[6];
    for (int i = 0; i < 6; i++)
        removed[i] = (i & 1) ? pop_back() : pop_front();
    printf("removed:");
    for (int i = 0; i < 6; i++)
        printf(" %d", removed[i]);
    printf("\n");
    printf("left:");
    for (unsigned i = 0; i < count; i++)
        printf(" %d", dq_get(i));
    printf("\n");

    /* sliding-window maximum over the original sequence, k = 4 */
    unsigned k = 4;
    int idx[14];
    unsigned lo = 0, len = 0;
    printf("winmax:");
    for (unsigned i = 0; i < 14u; i++) {
        while (len > lo && seq[idx[len - 1u]] <= seq[i])
            len--;
        idx[len++] = (int)i;
        if (i + 1u >= k) {
            while (idx[lo] + (int)k <= (int)i)
                lo++;
            printf(" %d", seq[idx[lo]]);
        }
    }
    printf("\n");
    printf("naive :");
    for (unsigned i = 0; i + k <= 14u; i++) {
        int m = seq[i];
        for (unsigned j = 1; j < k; j++)
            if (seq[i + j] > m)
                m = seq[i + j];
        printf(" %d", m);
    }
    printf("\n");
    free(buf);
    return 0;
}
