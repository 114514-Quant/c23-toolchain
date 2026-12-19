// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -Wdefinitely-not-a-flag
// DIAG: unrecognized|unknown
// NODIAG: error:
// An unknown -W... option produces a warning (GCC: "unrecognized
// command-line option"), not an error.
int main(void) { return 0; }
