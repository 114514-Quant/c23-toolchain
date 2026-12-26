// FEATURES: lang.gnu.builtins
// ORACLE: none
/* t09 — __has_builtin must agree with the call grammar: every name the
 * compiler implements probes as 1 and is callable below, an unknown name
 * probes as 0, and a portable guard still picks a working fallback.  The
 * `l`/`ll` bit-count forms, the parity/ffs families and
 * __builtin_frame_address / __builtin_return_address / __builtin_prefetch
 * used to be reported as available while Sema rejected every call (or, for
 * the unsuffixed 64-bit confusion, reported the wrong width contract).
 * ORACLE: none — asserts this compiler's own __has_builtin contract; gcc 13
 * implements a superset of names, so a gcc run would probe differently. */
#if !__has_builtin(__builtin_clzl) || !__has_builtin(__builtin_clzll) || \
    !__has_builtin(__builtin_ctzl) || !__has_builtin(__builtin_ctzll) || \
    !__has_builtin(__builtin_popcountl) || !__has_builtin(__builtin_popcountll) || \
    !__has_builtin(__builtin_parity) || !__has_builtin(__builtin_parityl) || \
    !__has_builtin(__builtin_parityll) || !__has_builtin(__builtin_ffs) || \
    !__has_builtin(__builtin_ffsl) || !__has_builtin(__builtin_ffsll) || \
    !__has_builtin(__builtin_frame_address) || \
    !__has_builtin(__builtin_return_address) || \
    !__has_builtin(__builtin_prefetch)
#error "the implemented builtins must be reported as builtins"
#endif

/* an unknown name is 0, and the supported families are still 1 */
#if __has_builtin(__builtin_nosuchbuiltin)
#error "__builtin_nosuchbuiltin must not be reported as a builtin"
#endif
#if !__has_builtin(__atomic_load_n) || !__has_builtin(__sync_fetch_and_add) || \
    !__has_builtin(__c11_atomic_load)
#error "the atomic families must be reported as builtins"
#endif

/* a portable guard picks the fallback and the fallback works */
static int popcountll(unsigned long long v) {
    int n = 0;
    while (v) {
        n += (int)(v & 1u);
        v >>= 1;
    }
    return n;
}

int main(void) {
#if __has_builtin(__builtin_popcountll)
    if (__builtin_popcountll(0xb5ull) != 5)
        return 10;
#else
    if (popcountll(0xb5ull) != 5)
        return 11;
#endif
    /* live calls for the names probed above */
    if (__builtin_clzl(1ul) != 63 || __builtin_clzll(1ull) != 63)
        return 20;
    if (__builtin_ctzl(0x10ul) != 4 || __builtin_ctzll(0x10ull) != 4)
        return 21;
    if (__builtin_popcountl(0x100000001ul) != 2)
        return 22;
    if (__builtin_parity(0x7u) != 1 || __builtin_parityl(0x100000001ul) != 0 ||
        __builtin_parityll(0x7ull) != 1)
        return 23;
    if (__builtin_ffs(-3) != 1 || __builtin_ffsl(0x100000001ul) != 1 ||
        __builtin_ffsll(0x100000001ull) != 1)
        return 24;
    __builtin_prefetch(&popcountll);
    __builtin_prefetch(&popcountll, 0);
    __builtin_prefetch(&popcountll, 0, 3);
    if (__builtin_frame_address(0) == 0 || __builtin_return_address(0) == 0)
        return 25;
    return 0;
}
