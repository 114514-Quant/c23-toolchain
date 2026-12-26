// FEATURES: lang.gnu.attr-aligned
// MODE: compile-fail
// ORACLE: gcc
// DIAG: requested alignment is not a power of 2
// Two aligned() requirements are validated individually: the invalid 3 is
// rejected even though a later, larger 8 would mask it (GCC rejects too).
typedef int t __attribute__((aligned(3), aligned(8)));
