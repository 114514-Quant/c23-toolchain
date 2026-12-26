// FEATURES: lang.stmt.switch lang.diag.case-dup
// MODE: compile-fail
// DIAG: error: duplicate \(or overlapping\) case value
// Reverse order of wide-range-vs-empty: the empty range 6 ... 3 comes
// first, then the real range 1 ... 6.
int f(int x) { switch (x) { case 6 ... 3: return 2; case 1 ... 6: return 1; } }
