/* The __builtin_isless family requires real floating-point arguments. */
// FEATURES: lang.gnu.builtins lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: none
// DIAG: real floating type
int main(void) {
    return __builtin_isless(1, 2);
}
