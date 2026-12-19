// FEATURES: lang.diag.constexpr lang.decl.constexpr
// MODE: compile-fail
// C23 6.7.1: a constexpr object shall be initialized with a constant expression
int v = 1;
constexpr int k = v;
