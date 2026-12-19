// FEATURES: lang.decl.constexpr
// MODE: compile-fail
// ORACLE: clang
// C23 6.7.1p5: a constexpr declaration shall contain an initializer
constexpr int k; /* constexpr without initializer */
int main(void) { return k; }
