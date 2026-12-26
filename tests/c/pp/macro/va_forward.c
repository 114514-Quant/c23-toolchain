// FEATURES: pp.va-args pp.nested-calls
// MODE: pp
// __VA_ARGS__ (including the separating commas) forms the argument list
// of the nested invocation.
#define INNER(a, b) [a | b]
#define OUTER(...) INNER(__VA_ARGS__)
int x = OUTER(1, 2);
