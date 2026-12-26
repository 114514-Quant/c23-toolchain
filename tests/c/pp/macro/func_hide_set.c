// FEATURES: pp.rescan pp.func-macro
// MODE: pp
// The macro's own name produced by its expansion is not replaced again,
// even when it forms a new invocation.
#define f(x) x + f
#define g(x) h(x)
#define h(x) x
int a = f(1)(2);
int b = f(f(1));
int c = g(g(1));
