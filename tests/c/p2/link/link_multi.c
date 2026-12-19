// FEATURES: lang.prog.multi-file lang.decl.storage-extern
// FILES: aux/link_multi_a.c aux/link_multi_b.c
// Cross-object linking: three translation units, cross-referencing functions
// and data in .text/.rodata/.data/.bss.  The linker must merge the sections
// of all four objects and resolve every cross-reference.
extern const int factor;          // .rodata of aux/link_multi_a.c
extern int counter;               // .data of aux/link_multi_a.c
extern int scratch[16];           // .bss of aux/link_multi_b.c
extern const char greeting[];     // .rodata of aux/link_multi_b.c
int twice(int v);                 // .text of aux/link_multi_a.c
int accumulate(int v);            // .text of aux/link_multi_b.c
int main(void) {
  int sum = 0;
  for (int i = 0; i < 8; i++) {
    scratch[i] = twice(i + 1);
    sum += accumulate(scratch[i]);
  }
  // twice(i+1) = 6*(i+1); accumulate returns the running total, so the sum of
  // the eight returned values is 6*(1+3+6+10+15+21+28+36) = 720.
  if (sum != 720) return 1;
  if (counter != 8) return 2;
  if (factor != 6) return 3;
  if (greeting[0] != 'h' || greeting[1] != 'i' || greeting[2] != 0) return 4;
  for (int i = 8; i < 16; i++)
    if (scratch[i] != 0) return 5;   // .bss must be zero-filled
  return 0;
}
