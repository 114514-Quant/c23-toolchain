// FEATURES: lang.diag.constexpr
// ORACLE: gcc
// MODE: compile-fail
// DIAG: error:
int main(void) { int n = 3; constexpr int w[n] = {1}; return 0; }
