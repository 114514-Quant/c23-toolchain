// FEATURES: pp.obj-macro lang.diag.options
// MODE: pp
// CFLAGS: -fPIE
// NODIAG: warning
// ORACLE: none
// -E with -fPIE is silent: the __PIE__ macros ARE defined in preprocessing
// mode, so the option IS used there (the -fsyntax-only warning does not apply).
#define P __PIE__
int x = P;
