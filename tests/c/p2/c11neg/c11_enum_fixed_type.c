// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.type.enum-fixed lang.decl.enum
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
enum e : int { A };
int main(void){ return A; }
