// FEATURES: lang.stmt.switch lang.diag.case-dup
// ORACLE: gcc
// MODE: compile-fail
// DIAG: error: duplicate \(or overlapping\) case value
// Two overlapping ranges are a duplicate.
int f(int x) { switch (x) { case 1 ... 10: return 1; case 8 ... 20: return 2; } }
