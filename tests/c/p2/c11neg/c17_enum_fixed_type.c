// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.type.enum-fixed lang.decl.enum
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
enum e : int { A };
int main(void){ return A; }
