// FEATURES: lang.gnu.builtins
// MODE: compile-fail
// ORACLE: none
// DIAG: integer constant 0 or 1
// __builtin_prefetch's rw argument must be the integer constant 0 or 1.
int a;
int main(void) { __builtin_prefetch(&a, 2); return 0; }
