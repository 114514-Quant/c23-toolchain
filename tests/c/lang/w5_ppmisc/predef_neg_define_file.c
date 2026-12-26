// FEATURES: pp.predef-std
// MODE: compile-fail
// ORACLE: none
// C23 6.10.10p3: none of the predefined macro names shall be the subject of a
// #define or #undef directive; __FILE__ is one of them. (clang 15 only warns
// here and the oracle harness passes -w, so the rejection cannot be
// auto-verified; gcc -pedantic-errors rejects.)
#define __FILE__ "my.c"
int main(void) { return 0; }
