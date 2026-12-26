// FEATURES: lang.diag.constexpr
// ORACLE: gcc
// MODE: compile-fail
// DIAG: error:
int main(void) { int x = 1; constexpr int k = x; return k; }
