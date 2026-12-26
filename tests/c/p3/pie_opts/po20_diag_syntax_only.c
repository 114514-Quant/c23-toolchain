// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -fpie
// DIAG: c23cc: warning: .*-fpie
// NODIAG: error
// ORACLE: none
// -fsyntax-only with a -fPIE-family option still reports the option as unused
// (no code generation happens, so the option really is not used).
int x;
