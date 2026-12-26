// FEATURES: lang.type.int-sizes lang.init.array
// FILES: aux/link_rodata_a.c aux/link_rodata_b.c
// String literals and const aggregates from two objects land in .rodata; the
// linker merges the input .rodata sections and keeps their contents intact.
extern const char msg_a[];
extern const char msg_b[];
extern const int primes[5];
int main(void) {
  if (msg_a[0] != 'a' || msg_a[1] != 0) return 1;
  if (msg_b[0] != 'b' || msg_b[1] != '!' || msg_b[2] != 0) return 2;
  int sum = 0;
  for (int i = 0; i < 5; i++) sum += primes[i];
  if (sum != 5 + 7 + 11 + 13 + 17) return 3;
  return 0;
}
