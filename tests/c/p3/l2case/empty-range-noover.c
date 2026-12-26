// FEATURES: lang.stmt.switch lang.diag.case-dup
// MODE: compile-fail
// DIAG: error: duplicate \(or overlapping\) case value
// An empty range (5 ... 4) still overlaps case 1 ... 6 by the endpoint formula, like GCC 13
// (the empty-range warning comes first, then the duplicate error).
int f(int x) { switch (x) { case 1 ... 6: return 1; case 5 ... 4: return 2; } }
