// FEATURES: lang.stmt.switch lang.diag.case-dup
// MODE: compile-fail
// DIAG: error: duplicate \(or overlapping\) case value
// A single case sharing an endpoint with an empty range is a duplicate, like GCC 13.
int f(int x) { switch (x) { case 5: return 1; case 5 ... 4: return 2; } }
