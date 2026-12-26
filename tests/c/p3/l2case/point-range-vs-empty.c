// FEATURES: lang.stmt.switch lang.diag.case-dup
// MODE: compile-fail
// DIAG: error: duplicate \(or overlapping\) case value
// A point range 5 ... 5 duplicates the empty range 5 ... 4 (same lower
// bound), like GCC 13.3.
int f(int x) { switch (x) { case 5 ... 5: return 1; case 5 ... 4: return 2; } }
