// FEATURES: lang.diag.constexpr
// MODE: compile-fail
// ORACLE: gcc
// DIAG: not an integer constant expression
constexpr int c = 2.0 + 3;
