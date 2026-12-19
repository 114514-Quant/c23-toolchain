// FEATURES: pp.digraph-hash pp.func-macro
// MODE: pp
// Digraphs inside macro invocations are ordinary preprocessing tokens.
#define F(x) x
int a = F(<:1:>);
int b = F(<%2%>);
