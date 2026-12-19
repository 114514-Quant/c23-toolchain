// FEATURES: lang.gnu.attribute lang.diag.warning
// MODE: compile
// NODIAG: directive ignored
__attribute__((unused)) static int a;
__attribute__((__unused__)) static int b;
__attribute__((deprecated, used)) static int c;
int main(void) { return 0; }
