// FEATURES: lang.diag.redecl
// MODE: compile-fail
// ORACLE: clang
// C23 6.7.1p6 / 6.9p2: register shall not appear in an external declaration.
register int x = 1;
