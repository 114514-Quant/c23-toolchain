// FEATURES: lang.decl.complex-declarator lang.diag.pedantic
// MODE: compile
/* ++/-- on a complex lvalue is a GNU extension: -Wpedantic must warn. */
// CFLAGS: -Wpedantic
// DIAG: ISO C does not support
double _Complex z;
int main(void) {
    ++z;
    --z;
    return 0;
}
