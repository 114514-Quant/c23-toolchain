// FEATURES: lang.gnu.alt-keywords
// MODE: compile-fail
// ORACLE: none
// DIAG: expected ',' or ';' before '\{' token
// a function definition's declarator cannot carry an asm label.
int f(void) __asm__("n04_g") { return 7; }
