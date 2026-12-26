// FEATURES: lang.prog.numeric lang.expr.bitwise lang.expr.shift lang.expr.subscript
// FEATURES: lang.stmt.for lang.stmt.while lang.init.array lang.decl.struct
// FEATURES: lang.expr.member lang.expr.pointer-arith
// MODE: run
// EXIT: 0
// ORACLE: any
/* CRC-32 (IEEE 802.3) computed two ways: bitwise, one bit per step, and
 * table-driven with a 256-entry table built at startup.
 *
 * The two implementations must agree on every input, the CRC must change
 * when a single bit of the message flips, and the table must be its own
 * consistency check: entry i is the bitwise CRC of the four bytes
 * i, i>>8, i>>16, i>>24.  A byte-at-a-time streaming update over a struct
 * keeps a running CRC across three chunks. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static uint32_t crc_bitwise(const unsigned char *p, size_t n) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (int b = 0; b < 8; b++)
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)(-(int32_t)(crc & 1u)));
    }
    return crc ^ 0xFFFFFFFFu;
}

static uint32_t table[256];

static void crc_table_build(void) {
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i;
        for (int b = 0; b < 8; b++)
            c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
        table[i] = c;
    }
}

static uint32_t crc_table(const unsigned char *p, size_t n) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++)
        crc = (crc >> 8) ^ table[(crc ^ p[i]) & 0xFFu];
    return crc ^ 0xFFFFFFFFu;
}

typedef struct {
    uint32_t state;
    long len;
} CrcStream;

static void cs_init(CrcStream *cs) {
    cs->state = 0xFFFFFFFFu;
    cs->len = 0;
}

static void cs_update(CrcStream *cs, const unsigned char *p, size_t n) {
    for (size_t i = 0; i < n; i++) {
        cs->state = (cs->state >> 8) ^ table[(cs->state ^ p[i]) & 0xFFu];
        cs->len++;
    }
}

static uint32_t cs_finish(const CrcStream *cs) {
    return cs->state ^ 0xFFFFFFFFu;
}

int main(void) {
    crc_table_build();

    /* the table must equal the bitwise CRC of the 4-byte pattern i,i>>8,... */
    int table_ok = 1;
    for (uint32_t i = 0; i < 256 && table_ok; i++) {
        unsigned char buf[4] = {(unsigned char)i, (unsigned char)(i >> 8),
                                (unsigned char)(i >> 16), (unsigned char)(i >> 24)};
        if (crc_bitwise(buf, 4) != table[i])
            table_ok = 0;
    }
    printf("table_ok=%d t0=%08x t255=%08x\n", table_ok,
           (unsigned)table[0], (unsigned)table[255]);

    const char *msgs[] = {
        "hello", "hello.", "a", "", "The quick brown fox",
        "packets travel in frames", "0123456789",
    };
    for (int i = 0; i < (int)(sizeof msgs / sizeof msgs[0]); i++) {
        uint32_t c1 = crc_bitwise((const unsigned char *)msgs[i], strlen(msgs[i]));
        uint32_t c2 = crc_table((const unsigned char *)msgs[i], strlen(msgs[i]));
        printf("%-26s len=%d crc=%08x agree=%d\n", msgs[i], (int)strlen(msgs[i]),
               (unsigned)c1, c1 == c2);
    }

    /* single-bit flips must change the CRC */
    unsigned char msg[16];
    strcpy((char *)msg, "sensitivity");
    uint32_t base = crc_table(msg, 12);
    int changed = 0;
    for (int bit = 0; bit < 8; bit++) {
        msg[3] ^= (unsigned char)(1u << bit);
        uint32_t c = crc_table(msg, 12);
        if (c != base)
            changed++;
        msg[3] ^= (unsigned char)(1u << bit);
    }
    printf("flips changed=%d of 8\n", changed);

    /* streaming: three chunks must equal the whole-buffer CRC */
    CrcStream cs;
    cs_init(&cs);
    cs_update(&cs, (const unsigned char *)"streaming ", 10);
    cs_update(&cs, (const unsigned char *)"crc over ", 9);
    cs_update(&cs, (const unsigned char *)"chunks", 6);
    uint32_t whole = crc_table((const unsigned char *)"streaming crc over chunks", 25);
    printf("stream %08x whole %08x len=%ld agree=%d\n", (unsigned)cs_finish(&cs),
           (unsigned)whole, cs.len, cs_finish(&cs) == whole);
    return 0;
}
