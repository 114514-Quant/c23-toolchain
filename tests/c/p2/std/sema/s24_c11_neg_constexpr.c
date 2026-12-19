// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.decl.constexpr lang.std.c23-kw-as-ident
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// `constexpr` is not a keyword in C11.
constexpr int x = 1;
int main(void) { return x - 1; }
