// FEATURES: lang.diag.constexpr
// ORACLE: gcc
// MODE: compile-fail
// DIAG: error:
constexpr _Atomic int a = 1;
