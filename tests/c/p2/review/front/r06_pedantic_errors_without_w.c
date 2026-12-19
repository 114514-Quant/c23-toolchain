// FEATURES: lang.std.c11-mode lang.std.strict-ansi
// Control for r05: without -w the same file is correctly rejected under
// `-pedantic-errors` (matching gcc 13), so the -w suppression in r05 is
// specifically the interaction of -w with -pedantic-errors — a dialect
// behavior pin pair, not a defect.
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// DIAG: empty initializer
int x = {};
