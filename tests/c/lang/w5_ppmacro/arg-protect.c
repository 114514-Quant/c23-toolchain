// FEATURES: pp.rescan pp.stringize pp.paste
// MODE: pp
// Operands of # and ## are not macro-expanded before substitution; a plain
// parameter is fully expanded first.
#define A 1
#define B 2
#define S(x) # x
#define J(a, b) a ## b
#define J2(a, b) J(a, b)
const char *s = S(A);
int p1[] = { J(A, B) };
int p2[] = { J2(A, B) };
