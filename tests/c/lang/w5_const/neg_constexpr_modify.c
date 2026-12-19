// FEATURES: lang.diag.constexpr lang.decl.constexpr
// MODE: compile-fail
// C23 6.7.1: constexpr objects are const and shall not be modified
constexpr int k = 1;
int main(void) { k = 2; return 0; }
