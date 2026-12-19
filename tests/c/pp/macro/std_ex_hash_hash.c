// FEATURES: pp.std-examples pp.paste pp.stringize
// MODE: pp
// C23 6.10.4.3 EXAMPLE: expanding hash_hash produces a new '##' token,
// but this new token is not the ## operator.
#define hash_hash # ## #
#define mkstr(a) # a
#define in_between(a) mkstr(a)
#define join(c, d) in_between(c hash_hash d)
char p[] = join(x, y);
