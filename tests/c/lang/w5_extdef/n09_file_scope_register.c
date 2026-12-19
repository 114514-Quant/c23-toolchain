// FEATURES: lang.diag.redecl
// MODE: compile-fail
// ORACLE: clang
// register shall not appear in an external declaration (C23 6.9p2).
register int x = 1;
