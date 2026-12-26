// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -no-PIE
// DIAG: unknown option '-no-PIE'
// ORACLE: none
// Only the lowercase -no-pie spelling exists (like GCC); -no-PIE is an error.
int x;
