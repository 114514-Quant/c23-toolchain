// FEATURES: lang.diag.constexpr
// ORACLE: gcc
// MODE: compile-fail
// DIAG: not an integer constant expression
constexpr int e = (int)(2.0 + 3);
