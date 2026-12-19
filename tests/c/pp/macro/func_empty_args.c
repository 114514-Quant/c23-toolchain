// FEATURES: pp.empty-args pp.func-macro
// MODE: pp
// Arguments consisting of no preprocessing tokens are allowed.
#define PAIR(a, b) { a, b }
#define WRAP(a) [ a ]
int p1 = PAIR(1, 2);
int p2 = PAIR(, 2);
int p3 = PAIR(1, );
int p4 = PAIR(, );
int w = WRAP();
