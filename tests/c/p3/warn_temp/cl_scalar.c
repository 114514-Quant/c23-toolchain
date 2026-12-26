// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: \.Lcl
// NODIAG: unused
// Block-scope scalar compound literal: the compiler-generated object (named
// '.Lcl') must never be reported as an unused variable under -Wall -Wextra.
int f(void) { return (int){7}; }
int main(void) { return f() - 7; }
