// FEATURES: lang.stmt.switch lang.diag.case-dup
// MODE: compile-fail
// DIAG: error: duplicate \(or overlapping\) case value
// Reverse order of point-range-vs-empty: the empty range 5 ... 4 comes
// first, then the point range 5 ... 5.
int f(int x) { switch (x) { case 5 ... 4: return 2; case 5 ... 5: return 1; } }
