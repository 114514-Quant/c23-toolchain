// FEATURES: lang.std.gnu-ext-pre23 lang.lex.int-bin
// MODE: compile
// CFLAGS: -std=c11
// without -pedantic the extension is accepted silently (GCC behaviour)
int x = 0b1010;
