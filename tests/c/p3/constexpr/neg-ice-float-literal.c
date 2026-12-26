// FEATURES: lang.diag.constexpr
// ORACLE: gcc
// MODE: compile-fail
// DIAG: not an integer constant expression
constexpr int b = 5.0;
