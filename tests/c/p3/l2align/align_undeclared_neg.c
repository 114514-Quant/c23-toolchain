// FEATURES: lang.gnu.attr-aligned
// MODE: compile-fail
// ORACLE: gcc
// DIAG: requested alignment is not an integer constant
// An undeclared aligned(N) argument is rejected (GCC: the name is undeclared;
// here the argument is not an integer constant expression).
typedef int t __attribute__((aligned(no_such_name)));
