// FEATURES: pp.func-macro
// MODE: pp
// Commas between matching inner parentheses do not separate arguments.
#define ADD(a, b) ((a) + (b))
#define FIRST(a, b) a
#define CALL(f, args) f args
int x = FIRST((1, 2), 3);
int y = CALL(ADD, (4, 5));
