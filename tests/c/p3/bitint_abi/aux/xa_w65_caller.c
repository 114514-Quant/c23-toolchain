/* clang-compiled caller: drives c23cc-compiled wide _BitInt functions.
 * Built to aux/xa_w65_caller.s; run65/run128 return values main checks. */
extern _BitInt(65) half65(_BitInt(65) x);
extern _BitInt(65) mix65(_BitInt(65) a, int n, _BitInt(65) b);
extern _BitInt(128) sq128(_BitInt(128) x);
long long run65(void) {
  _BitInt(65) a = half65((_BitInt(65))10000000000000000wb);
  _BitInt(65) b = mix65((_BitInt(65))5wb, 3, (_BitInt(65))100wb);
  return (long long)(a - b);
}
long long run128lo(void) {
  _BitInt(128) s = sq128((_BitInt(128))1000000wb);
  return (long long)s;
}
