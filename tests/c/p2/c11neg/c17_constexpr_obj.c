// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.decl.constexpr lang.std.c23-kw-as-ident
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
constexpr int x = 1;
int main(void){ return x; }
