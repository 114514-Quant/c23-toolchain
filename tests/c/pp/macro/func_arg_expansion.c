// FEATURES: pp.func-macro pp.rescan
// MODE: pp
// Arguments are completely macro-replaced before substitution (except as
// operands of # and ##).
#define DOUBLE(x) ((x) * 2)
#define FOUR 4
#define APPLY(m, v) m(v)
int a = DOUBLE(FOUR);
int b = APPLY(DOUBLE, FOUR);
