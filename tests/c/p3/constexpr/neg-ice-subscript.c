// FEATURES: lang.diag.constexpr
// ORACLE: gcc
// MODE: compile-fail
// DIAG: error:
constexpr int a[3] = {1, 2, 3};
int main(void) { switch (0) { case a[1]: break; } return 0; }
