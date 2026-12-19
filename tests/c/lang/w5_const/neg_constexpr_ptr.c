// FEATURES: lang.diag.constexpr lang.decl.constexpr
// MODE: compile-fail
// C23 6.7.1: a constexpr object shall have integer type
int g;
constexpr int *p = &g;
