// FEATURES: lang.diag.constexpr
// ORACLE: gcc
// MODE: compile-fail
// DIAG: error:
struct S { int x; };
constexpr struct S s = {1};
int main(void) { s.x = 2; return 0; }
