// FEATURES: lang.stmt.switch lang.diag.case-dup
// MODE: compile-fail
// DIAG: error: duplicate \(or overlapping\) case value
// A real range 1 ... 6 overlaps the empty range 6 ... 3 (6 is inside the
// real range), like GCC 13.3.
int f(int x) { switch (x) { case 1 ... 6: return 1; case 6 ... 3: return 2; } }
