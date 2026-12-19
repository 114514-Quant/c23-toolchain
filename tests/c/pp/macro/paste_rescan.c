// FEATURES: pp.paste pp.rescan
// MODE: pp
// The token resulting from ## is available for further macro replacement.
#define A 1
#define B 2
#define AB 42
#define GLUE(x, y) x ## y
int v = GLUE(A, B);
