// FEATURES: lang.gnu.attr-aligned
// MODE: compile-fail
// ORACLE: gcc
// DIAG: requested alignment is not a power of 2
// aligned(3) is not a power of 2 and is rejected (GCC), not rounded up.
typedef int t __attribute__((aligned(3)));
