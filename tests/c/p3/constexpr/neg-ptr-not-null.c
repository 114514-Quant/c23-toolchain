// FEATURES: lang.diag.constexpr
// ORACLE: gcc
// MODE: compile-fail
// DIAG: error:
constexpr const char *p = "x";
