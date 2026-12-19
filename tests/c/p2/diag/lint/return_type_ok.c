// FEATURES: lang.diag.warning lang.diag.return-type
// MODE: compile
// CFLAGS: -Wall
// NODIAG: control reaches end
int f(void) { return 1; }
void g(void) { }
int main(void) { g(); return f(); }
