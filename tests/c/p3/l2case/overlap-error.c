// FEATURES: lang.stmt.switch lang.diag.case-dup
// ORACLE: gcc
// MODE: compile-fail
// DIAG: error: duplicate \(or overlapping\) case value
// A single case value inside a range is a duplicate.
int f(int x) { switch (x) { case 1 ... 5: return 1; case 3: return 2; } }
