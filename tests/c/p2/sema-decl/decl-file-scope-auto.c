// FEATURES: lang.diag.redecl
// MODE: compile-fail
// ORACLE: clang
// C23 6.9p2: auto shall not appear in an external declaration.
auto int x = 1;
