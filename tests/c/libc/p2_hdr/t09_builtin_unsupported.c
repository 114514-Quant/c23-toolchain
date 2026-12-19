// FEATURES: lang.gnu.builtins
// ORACLE: none
/* t09 — __has_builtin must tell the truth about names the compiler does NOT
 * implement: __builtin_clzll, __builtin_ctzll, __builtin_popcountll,
 * __builtin_frame_address and __builtin_return_address used to be reported
 * as available while Sema rejected every call.  The guard below must take
 * the fallback branch, and the fallback must compile and run.
 * ORACLE: none — asserts this compiler's own __has_builtin contract; gcc 13
 * implements all of these and would report 1 (and reject the #error). */
#if __has_builtin(__builtin_clzll)
#error "__builtin_clzll must not be reported as a builtin"
#endif
#if __has_builtin(__builtin_ctzll)
#error "__builtin_ctzll must not be reported as a builtin"
#endif
#if __has_builtin(__builtin_popcountll)
#error "__builtin_popcountll must not be reported as a builtin"
#endif
#if __has_builtin(__builtin_frame_address)
#error "__builtin_frame_address must not be reported as a builtin"
#endif
#if __has_builtin(__builtin_return_address)
#error "__builtin_return_address must not be reported as a builtin"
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
    /* an unknown name is 0 too, and the supported families are still 1 */
#if __has_builtin(__builtin_nosuchbuiltin)
    return 20;
#endif
#if !__has_builtin(__atomic_load_n) || !__has_builtin(__sync_fetch_and_add) || \
    !__has_builtin(__c11_atomic_load)
    return 21;
#endif
    return 0;
}
