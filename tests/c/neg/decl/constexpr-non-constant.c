// FEATURES: lang.diag.constexpr
// MODE: compile-fail
// ORACLE: none
// 6.7.2p5 - a constexpr initializer shall be an integer constant expression
int v = 1;
constexpr int n = v;
