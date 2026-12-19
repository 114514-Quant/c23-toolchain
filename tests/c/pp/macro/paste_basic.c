// FEATURES: pp.paste
// MODE: pp
#define CAT(a, b) a ## b
#define XCAT(a, b) CAT(a, b)
int CAT(v, 1);
int XCAT(v, 2);
unsigned long CAT(x, u) = CAT(1, 2u);
