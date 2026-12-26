// FEATURES: lang.prog.multi-file lang.decl.array-declarator lang.decl.pointer-declarator
// Linking seven objects: each contributes a function and a data item, and one
// object holds a table of pointers to the other objects' functions (absolute
// relocations in .data against .text symbols) plus references to their data.
// FILES: aux/link_many_0.c aux/link_many_1.c aux/link_many_2.c aux/link_many_3.c aux/link_many_4.c aux/link_many_5.c
extern const int weights[5];
extern int (*const fns[5])(int);
int main(void) {
  int total = 0;
  for (int i = 0; i < 5; i++) {
    int v = fns[i](i + 1);
    if (v != weights[i]) return 10 + i;
    total += v;
  }
  // weights: 2, 8, 18, 32, 50  (2*k^2 for k=1..5)
  if (total != 110) return 1;
  return 0;
}
