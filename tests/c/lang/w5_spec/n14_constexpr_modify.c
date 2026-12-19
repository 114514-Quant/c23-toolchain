// FEATURES: lang.decl.constexpr
// MODE: compile-fail
// ORACLE: clang
// C23 6.7.1p7: an object declared with constexpr shall not be modified
constexpr int k = 5;
int main(void) { k = 6; return k; }
