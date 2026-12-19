// FEATURES: lang.diag.redecl
// MODE: compile-fail
// ORACLE: clang
// auto shall not appear in an external declaration (C23 6.9p2).
auto int x = 1;
