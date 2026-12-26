// FEATURES: lang.gnu.alt-keywords
// MODE: compile-fail
// ORACLE: none
// an asm label needs a string literal.
void f(void) __asm__();
