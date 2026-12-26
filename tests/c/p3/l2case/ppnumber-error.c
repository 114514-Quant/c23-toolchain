// FEATURES: lang.stmt.switch lang.lex.int-dec
// ORACLE: gcc
// MODE: compile-fail
// `1...5` without whitespace is one pp-number (like GCC), not `1` `...` `5`.
int f(int x) { switch (x) { case 1...5: return 1; } return 0; }
