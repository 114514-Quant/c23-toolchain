// FEATURES: pp.paste
// MODE: pp
// ## concatenates pp-tokens into a single new token of various kinds.
#define J(a, b) a ## b
int a = J(1, 2);
int b = J(0x1, F);
double c = J(1, .5);
int d = J(+, +);
int e = J(<, <);
int f = J(&, &);
