// FEATURES: lang.diag.unused
// MODE: compile
// CFLAGS: -Wall
// DIAG: warning: 'unused_helper' defined but not used \[-Wunused-function\]
// DIAG: label 'unused_label' defined but not used \[-Wunused-label\]
// An unused static function and an unused label are both diagnosed.
static int unused_helper(void) { return 1; }
int main(void) { unused_label: return 0; }
