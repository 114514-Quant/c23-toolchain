// FEATURES: pp.paste pp.rescan
// MODE: pp
// The token formed by ## takes part in the subsequent rescan: 'ab' is a
// macro name, so the pasted result is replaced.
#define ab Q
#define CAT(a, b) a ## b
int v = CAT(a, b);
