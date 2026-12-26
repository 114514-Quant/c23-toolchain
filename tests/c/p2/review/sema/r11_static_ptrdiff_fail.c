// FEATURES: lang.expr.const-expr lang.init.static-address
// MODE: compile-fail
// CFLAGS: -std=c23 -pedantic-errors
// A pointer difference is not an address constant: it cannot initialize a static
// object (C11 6.6p7; GCC: "initializer element is not constant").
int a[4];
static int d = &a[3] - a;
int main(void) { return d; }
