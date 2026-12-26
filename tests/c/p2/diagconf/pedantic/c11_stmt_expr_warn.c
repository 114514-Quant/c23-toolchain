// FEATURES: lang.diag.pedantic lang.gnu.stmt-expr
// MODE: compile
// CFLAGS: -std=c11 -pedantic
// DIAG: warning: .* \[-Wpedantic\]
// A statement expression is a GNU extension: -pedantic warns but the
// compile succeeds.
int main(void) { int x = ({ 1 + 1; }); return x; }
