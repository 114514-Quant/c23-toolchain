// FEATURES: pp.std-examples pp.va-opt pp.rescan pp.digraph-hash
// MODE: pp
// C23 6.10.4.1 EXAMPLE 1: the ')' inside LPAREN()'s invocation does not end
// F's argument list; '<:' is the '[' digraph; the trailing ')' of F's
// replacement list closes G's invocation.
#define LPAREN() (
#define G(Q) 42
#define F(R, X, ...) __VA_OPT__(G R X))
int x = F(LPAREN(), 0, <:-);
