// FEATURES: lang.prog.numeric lang.expr.bitwise lang.expr.shift lang.expr.arith
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.switch lang.func.recursion
// FEATURES: lang.init.array lang.expr.subscript lang.decl.struct lang.expr.member
// MODE: run
// EXIT: 0
// ORACLE: any
/* Gray codes: binary/reflected Gray code encode and decode, the cyclic
 * sequence, and two classic applications.
 *
 * The encode step is g = n ^ (n >> 1); the decode step undoes it by
 * prefix-xor.  The program prints the 5-bit sequence, verifies the decode
 * against a recursive reference, uses the changing bit of successive Gray
 * words to drive the moves of the towers of Hanoi, and walks a 4-bit
 * hypercube so that every vertex is visited exactly once. */
#include <stdio.h>
#include <stdint.h>

static uint32_t gray_encode(uint32_t n) {
    return n ^ (n >> 1);
}

/* recursive reference decoder: prefix xor of all bits above position 0 */
static uint32_t gray_decode_rec(uint32_t g, uint32_t acc, int bit) {
    if (bit < 0)
        return acc;
    uint32_t b = ((g >> bit) & 1u) ^ ((acc >> (bit + 1)) & 1u);
    return gray_decode_rec(g, acc | (b << bit), bit - 1);
}

static uint32_t gray_decode(uint32_t g) {
    uint32_t n = g;
    n ^= n >> 16;
    n ^= n >> 8;
    n ^= n >> 4;
    n ^= n >> 2;
    n ^= n >> 1;
    return n;
}

static int popcount32(uint32_t v) {
    int n = 0;
    while (v) {
        n++;
        v &= v - 1;
    }
    return n;
}

/* position of the single bit that differs between two successive gray
 * words; returns -1 when they differ in more than one bit */
static int changed_bit(uint32_t a, uint32_t b) {
    uint32_t d = a ^ b;
    if (popcount32(d) != 1)
        return -1;
    for (int i = 0; i < 32; i++)
        if ((d >> i) & 1u)
            return i;
    return -1;
}

/* towers of hanoi: disk to move i is the position of the changed bit
 * between gray(i-1) and gray(i); direction from the parity of popcount */
static void hanoi_moves(int n, int *disk, int *dir) {
    uint32_t prev = 0;
    for (uint32_t i = 1; i <= (uint32_t)n; i++) {
        uint32_t g = gray_encode(i);
        int bit = changed_bit(prev, g);
        disk[i - 1] = bit;
        dir[i - 1] = (popcount32(i) % 2 == 1) ? 1 : -1;
        prev = g;
    }
}

int main(void) {
    /* the full 5-bit reflected Gray sequence */
    for (uint32_t i = 0; i < 32; i++) {
        uint32_t g = gray_encode(i);
        for (int b = 4; b >= 0; b--)
            putchar('0' + (int)((g >> b) & 1u));
        putchar(i == 31 ? '\n' : ' ');
    }

    /* encode/decode round trip over the whole 16-bit range, checked
     * against the recursive decoder */
    int bad = 0;
    for (uint32_t i = 0; i < 65536u; i++) {
        uint32_t g = gray_encode(i);
        if (gray_decode(g) != i || gray_decode_rec(g, 0, 31) != i)
            bad++;
    }
    printf("roundtrip bad=%d\n", bad);

    /* successive gray words differ in exactly one bit; the sequence is
     * cyclic, so 31 -> 0 also differs in one bit */
    int ok = 1;
    for (uint32_t i = 0; i < 32; i++) {
        uint32_t a = gray_encode(i);
        uint32_t b = gray_encode((i + 1) & 31u);
        if (popcount32(a ^ b) != 1)
            ok = 0;
    }
    printf("cyclic ok=%d\n", ok);

    /* the changed bit between gray(i-1) and gray(i) enumerates the disks
     * of the hanoi solution for 4 disks */
    int disk[16], dir[16];
    hanoi_moves(15, disk, dir);
    printf("hanoi disks ");
    for (int i = 0; i < 15; i++)
        printf("%d ", disk[i]);
    printf("\nhanoi dirs  ");
    for (int i = 0; i < 15; i++)
        printf("%d ", dir[i]);
    printf("\n");

    /* hypercube walk: following the changed bit visits all 16 vertices of
     * the 4-cube exactly once and returns to the start */
    int seen[16] = {0};
    uint32_t v = 0;
    int distinct = 0;
    for (uint32_t i = 0; i < 16; i++) {
        if (!seen[v]) {
            seen[v] = 1;
            distinct++;
        }
        v ^= 1u << changed_bit(gray_encode(i), gray_encode((i + 1) & 15u));
    }
    printf("cube distinct=%d back_home=%d\n", distinct, v == 0);

    /* gray code of a fixed table: the i-th entry and its decode */
    uint32_t table[6] = {0u, 1u, 5u, 27u, 255u, 4095u};
    for (int i = 0; i < 6; i++)
        printf("g(%u)=%u d=%u\n", (unsigned)table[i],
               (unsigned)gray_encode(table[i]),
               (unsigned)gray_decode(gray_encode(table[i])));
    return 0;
}
