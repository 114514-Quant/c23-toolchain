// FEATURES: lang.stmt.switch lang.diag.syntax
// ORACLE: gcc
// MODE: compile-fail
// DIAG: error: expression is not an integer constant expression
// Case-range endpoints must be integer constant expressions.
int f(int y) { switch (y) { case y ... 5: return 1; } return 0; }
