// FEATURES: lang.decl.array-declarator lang.diag.pedantic
// MODE: compile-fail
// ORACLE: none
// CFLAGS: -std=c2x -pedantic-errors
// C23 6.7.6.2p1: the size expression shall be greater than zero.  In strict
// ISO mode (-std=c2x) a zero-length array is rejected even with
// -pedantic-errors off the GNU-extension path; here it is an outright error.
int a[0];
