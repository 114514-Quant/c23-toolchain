// FEATURES: pp.func-macro
// MODE: pp
#define ADD(a, b) ((a) + (b))
#define NEG(a) (-(a))
int x = ADD(1, 2); int y = NEG(ADD(3, 4));
