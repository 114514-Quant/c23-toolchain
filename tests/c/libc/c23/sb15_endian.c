// FEATURES: libc.stdbit.__STDC_ENDIAN_LITTLE__ libc.stdbit.__STDC_ENDIAN_BIG__ libc.stdbit.__STDC_ENDIAN_NATIVE__
// MODE: run
// EXIT: 0
// __STDC_ENDIAN_* are integer constant expressions; on x86_64 the native
// byte order is little-endian (docs/DESIGN.md §2).
#include <stdbit.h>

#if !defined(__STDC_ENDIAN_LITTLE__) || !defined(__STDC_ENDIAN_BIG__) || !defined(__STDC_ENDIAN_NATIVE__)
#error "stdbit.h must define all three __STDC_ENDIAN_* macros"
#endif
#if __STDC_ENDIAN_LITTLE__ == __STDC_ENDIAN_BIG__
#error "little and big endian values must differ"
#endif
#if __STDC_ENDIAN_NATIVE__ != __STDC_ENDIAN_LITTLE__
#error "x86_64 is little-endian"
#endif

int main(void) {
    if (__STDC_ENDIAN_LITTLE__ == __STDC_ENDIAN_BIG__) return 1;
    if (__STDC_ENDIAN_NATIVE__ != __STDC_ENDIAN_LITTLE__) return 2;
    return 0;
}
