/* clang-compiled callee: structs containing wide _BitInt members.  A 16-byte
 * struct of one _BitInt(96) travels in two INTEGER eightbytes; 24-byte ones go
 * to MEMORY/sret. */
struct one96 { _BitInt(96) v; };                     /* 16 bytes, align 8 */
struct pair96 { _BitInt(96) lo; _BitInt(32) hi; };   /* 24 bytes, align 8 */
struct big96 { char c; _BitInt(96) v; };             /* 24 bytes, align 8 */
struct one96 mkone(_BitInt(96) v) {
  struct one96 o;
  o.v = v;
  return o;
}
struct pair96 mkpair(_BitInt(96) lo, int hi) {
  struct pair96 p;
  p.lo = lo;
  p.hi = (_BitInt(32))hi;
  return p;
}
_BitInt(96) getv(struct big96 b) { return b.v; }
