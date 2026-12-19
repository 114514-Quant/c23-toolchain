// FEATURES: pp.func-macro
// MODE: pp
// A parameter may appear several times in the replacement list.
#define TWICE(x) x x
#define SWAP3(a, b, c) c a b
int a = TWICE(9);
int b = SWAP3(1, 2, 3);
