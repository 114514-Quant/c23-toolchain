// FEATURES: lang.diag.werror lang.diag.unused
// MODE: compile-fail
// CFLAGS: -Werror=unused-label
// DIAG: error: label 'lbl' defined but not used
int main(void) { lbl: return 0; }
