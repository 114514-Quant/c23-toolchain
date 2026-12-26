// FEATURES: pp.rescan
// MODE: pp
// Mutually recursive macros stop at the first re-encounter of a blue-painted
// name: A expands to B, B to A, and the final A is left alone.
#define A B
#define B A
int x = A;
int y = B;
