// FEATURES: lang.prog.sort lang.expr.shift lang.stmt.while lang.func.definition
// MODE: run
// EXIT: 0
// ORACLE: any
// Shell sort under three gap sequences (Shell, Hibbard, Knuth) on identical
// inputs: reports shift counts, verifies sortedness and permutation, and names
// the cheapest sequence per input.
#include <stdio.h>

typedef struct {
  const char *name;
  int gaps[32];
  int ngaps;
} Seq;

static void shell_sort(int *v, unsigned n, const int *gaps, int ng, unsigned long *shifts) {
  unsigned long sh = 0;
  for (int gi = ng - 1; gi >= 0; gi--) {
    int h = gaps[gi];
    if (h >= (int)n)
      continue;
    for (int i = h; i < (int)n; i++) {
      int x = v[i];
      int j = i;
      while (j >= h && v[j - h] > x) {
        v[j] = v[j - h];
        j -= h;
        sh++;
      }
      v[j] = x;
    }
  }
  *shifts = sh;
}

static int is_sorted(const int *v, unsigned n) {
  for (unsigned i = 0; i + 1 < n; i++)
    if (v[i] > v[i + 1])
      return 0;
  return 1;
}

static int is_perm(const int *a, const int *b, unsigned n) {
  long s1 = 0, s2 = 0, x1 = 0, x2 = 0;
  for (unsigned i = 0; i < n; i++) {
    s1 += a[i];
    s2 += b[i];
    x1 ^= a[i];
    x2 ^= b[i];
  }
  return s1 == s2 && x1 == x2;
}

static void fill_lcg(int *v, unsigned n, unsigned seed) {
  unsigned s = seed;
  for (unsigned i = 0; i < n; i++) {
    s = s * 1664525u + 1013904223u;
    v[i] = (int)(s % 4096u);
  }
}

static void copy_arr(int *dst, const int *src, unsigned n) {
  for (unsigned i = 0; i < n; i++)
    dst[i] = src[i];
}

#define SZ 64

int main(void) {
  int base[SZ], work[SZ];
  int ref[SZ];
  fill_lcg(base, SZ, 99u);
  copy_arr(ref, base, SZ);
  for (unsigned i = 1; i < SZ; i++) { /* reference insertion sort */
    int x = ref[i];
    unsigned j = i;
    while (j > 0 && ref[j - 1] > x) {
      ref[j] = ref[j - 1];
      j--;
    }
    ref[j] = x;
  }

  Seq seqs[3];
  seqs[0].name = "shell";
  seqs[0].ngaps = 0;
  for (int h = SZ / 2; h > 0; h /= 2)
    seqs[0].gaps[seqs[0].ngaps++] = h;
  seqs[1].name = "hibbard";
  seqs[1].ngaps = 0;
  for (int h = 1; h < SZ; h = 2 * h + 1)
    seqs[1].gaps[seqs[1].ngaps++] = h;
  seqs[2].name = "knuth";
  seqs[2].ngaps = 0;
  for (int h = 1; h < SZ / 3; h = 3 * h + 1)
    seqs[2].gaps[seqs[2].ngaps++] = h;

  unsigned long shifts[3];
  for (int s = 0; s < 3; s++) {
    copy_arr(work, base, SZ);
    shell_sort(work, SZ, seqs[s].gaps, seqs[s].ngaps, &shifts[s]);
    printf("%-8s gaps:", seqs[s].name);
    for (int g = seqs[s].ngaps - 1; g >= 0; g--)
      printf(" %d", seqs[s].gaps[g]);
    printf("\n  shifts=%lu sorted=%d perm=%d\n", shifts[s], is_sorted(work, SZ),
           is_perm(work, ref, SZ));
  }
  int best = 0;
  for (int s = 1; s < 3; s++)
    if (shifts[s] < shifts[best])
      best = s;
  printf("fewest shifts: %s\n", seqs[best].name);
  return 0;
}
