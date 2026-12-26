// FEATURES: lang.gnu.alt-keywords
// MODE: compile-fail
// ORACLE: none
// DIAG: aliased to undefined symbol
// an alias target is resolved by assembly name: 'foo' carries the asm label
// 'n03_bar', so no symbol named 'foo' exists and the alias is undefined.
int foo(void) __asm__("n03_bar");
int foo(void) { return 5; }
int a(void) __attribute__((alias("foo")));
