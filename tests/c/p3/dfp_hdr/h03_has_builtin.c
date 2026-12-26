// FIX-P2-MAN102: __has_builtin knows the decimal infinity/NaN builtins.
// FEATURES: lang.c23.decimal-float pp.has-builtin
#include <stdio.h>

#if __has_builtin(__builtin_infd32) && __has_builtin(__builtin_infd64) && __has_builtin(__builtin_infd128)
#define HAS_INF 1
#else
#define HAS_INF 0
#endif
#if __has_builtin(__builtin_nand32) && __has_builtin(__builtin_nand64) && __has_builtin(__builtin_nand128)
#define HAS_NAN 1
#else
#define HAS_NAN 0
#endif
#if __has_builtin(__builtin_nansd32) && __has_builtin(__builtin_nansd64) && __has_builtin(__builtin_nansd128)
#define HAS_NANS 1
#else
#define HAS_NANS 0
#endif

int main(void)
{
	printf("%d %d %d\n", HAS_INF, HAS_NAN, HAS_NANS);
	return 0;
}
