// FEATURES: lang.gnu.attribute lang.diag.warning
// MODE: compile
// DIAG: 'frobnicate' attribute directive ignored
__attribute__((frobnicate)) int x;
int main(void) { return 0; }
