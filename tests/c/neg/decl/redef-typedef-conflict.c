// FEATURES: lang.diag.redecl
// MODE: compile-fail
// 6.7p3 - typedef redefinition with a different type
typedef int T;
typedef double T;
