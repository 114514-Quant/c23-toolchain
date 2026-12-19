// FEATURES: lang.decl.attr-std lang.gnu.attr-noreturn lang.gnu.attribute
// MODE: compile
[[noreturn]] void die(void);
__attribute__((noreturn)) void die2(void) { die(); }
__attribute__((__noreturn__)) void die3(void) { die2(); }
