// FEATURES: lang.gnu.attr-aligned
// MODE: compile-fail
// ORACLE: gcc
// DIAG: requested alignment is negative
// A negative aligned(N) argument is rejected (GCC: "requested alignment is
// negative"), not silently dropped or wrapped around.
typedef int t __attribute__((aligned(-1)));
