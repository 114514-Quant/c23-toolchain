// FEATURES: lang.gnu.alt-keywords
// MODE: compile-fail
// ORACLE: none
// two different asm labels for the same name are rejected.
void f(void) __asm__("a1");
void f(void) __asm__("a2");
