// FEATURES: lang.stmt.switch lang.diag.case-dup
// MODE: compile-fail
// DIAG: error: duplicate \(or overlapping\) case value
// Two consecutive ranges sharing an endpoint still overlap.
int f(int x) { switch (x) { case 1 ... 2: return 1; case 2 ... 3: return 2; } }
