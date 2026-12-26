// FEATURES: lang.diag.constexpr
// MODE: compile-fail
// 6.7.11p4 - a static initializer shall be a constant expression
int v = 1;
int s = v;
