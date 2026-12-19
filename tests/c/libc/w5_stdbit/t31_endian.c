// FEATURES: libc.stdbit.__STDC_ENDIAN_LITTLE__ libc.stdbit.__STDC_ENDIAN_BIG__ libc.stdbit.__STDC_ENDIAN_NATIVE__
// MODE: run
// EXIT: 0
// __STDC_ENDIAN_* (C23 N3220 §7.18.1p3-4): LITTLE and BIG are distinct
// integer constant expressions (their values are implementation-defined); on
// x86_64 the native order is little-endian.
#include <stdio.h>
#include <stdbit.h>

#if !defined(__STDC_ENDIAN_LITTLE__) || !defined(__STDC_ENDIAN_BIG__) || !defined(__STDC_ENDIAN_NATIVE__)
#error "stdbit.h must define all three __STDC_ENDIAN_* macros"
#endif

int main(void) {
    printf("%d\n", __STDC_ENDIAN_LITTLE__ != __STDC_ENDIAN_BIG__);
    printf("%d\n", __STDC_ENDIAN_NATIVE__ == __STDC_ENDIAN_LITTLE__);
    return 0;
}
