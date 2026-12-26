// FEATURES: lang.gnu.builtins
// MODE: compile-fail
// ORACLE: none
// DIAG: expects an integer argument
// __builtin_popcount requires an integer argument.
int a;
int main(void) { return __builtin_popcount(&a); }
