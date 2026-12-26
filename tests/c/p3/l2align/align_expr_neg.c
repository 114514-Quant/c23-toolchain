// FEATURES: lang.gnu.attr-aligned
// MODE: compile-fail
// ORACLE: gcc
// DIAG: requested alignment is not an integer constant
// A non-constant aligned(N) argument is rejected (GCC: the argument must be an
// integer constant expression).
extern int x;
typedef int t __attribute__((aligned(x)));
