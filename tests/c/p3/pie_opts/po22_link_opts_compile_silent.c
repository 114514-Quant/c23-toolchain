// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -pie -no-pie
// NODIAG: warning
// ORACLE: none
// -pie/-no-pie are link options and are silently ignored in the modes that do
// not link (no warning, unlike the -fPIE family in -fsyntax-only mode).
int x;
