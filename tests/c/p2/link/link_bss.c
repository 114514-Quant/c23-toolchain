// FEATURES: lang.decl.array-declarator lang.prog.multi-file
// FILES: aux/link_bss_a.c
// A large .bss array in a second object: the linker must give it space in the
// zero-filled part of the load segment (NOBITS), not in the file image.
extern long big[4096];
extern int zero_init;
int main(void) {
  for (int i = 0; i < 4096; i++)
    if (big[i] != 0) return 1;
  if (zero_init != 0) return 2;
  big[0] = 123456789L;
  big[4095] = -1;
  if (big[0] != 123456789L || big[4095] != -1) return 3;
  return 0;
}
