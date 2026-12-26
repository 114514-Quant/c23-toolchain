// p3/bitint_abi/xi_w96_struct: structs containing wide _BitInt members across the
// clang/c23cc boundary - a 16-byte struct of one _BitInt(96) travels in two INTEGER
// registers, 24-byte ones go by MEMORY (hidden sret pointer in %rdi)
// ORACLE: clang compiles this main against the same aux .s.
// FILES: aux/xa_w96_struct.s
// FEATURES: lang.type.bitint lang.func.struct-arg lang.func.struct-ret
#include <stdio.h>
typedef _BitInt(96) b96;
typedef _BitInt(32) b32;
struct one96 { b96 v; };
struct pair96 { b96 lo; b32 hi; };
struct big96 { char c; b96 v; };
extern struct one96 mkone(b96 v);
extern struct pair96 mkpair(b96 lo, int hi);
extern b96 getv(struct big96 b);
int main(void) {
  struct one96 o = mkone((_BitInt(96))1234567890123456789wb);
  struct pair96 p = mkpair((_BitInt(96))1234567890123456789wb, 42);
  struct big96 b;
  b.c = 7;
  b.v = (b96)0 - ((b96)1 << 90);
  int ok = o.v == (_BitInt(96))1234567890123456789wb;
  ok &= p.lo == (_BitInt(96))1234567890123456789wb && p.hi == 42wb;
  ok &= getv(b) == (b96)0 - ((b96)1 << 90);
  ok &= sizeof(struct one96) == 16 && sizeof(struct pair96) == 24
     && sizeof(struct big96) == 24;
  printf("%d %d %d\n", (int)(o.v == (_BitInt(96))1234567890123456789wb),
         (int)(p.lo == (_BitInt(96))1234567890123456789wb), ok);
  return ok ? 0 : 1;
}
