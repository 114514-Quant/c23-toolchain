// FEATURES: lang.prog.sort lang.prog.numeric lang.decl.array-declarator lang.stmt.for
// MODE: run
// EXIT: 0
// ORACLE: any
// Score pipeline: stable counting sort on 0..100 scores, a decade histogram,
// threshold ranks and a percentile lookup, all cross-checked against an
// insertion sort of the same records.
#include <stdio.h>

#define NSTU 40
#define MAXSCORE 100

typedef struct {
  int score;
  int id;
} Rec;

static void counting_sort(Rec *out, const Rec *in, unsigned n, int *cnt, int maxscore) {
  for (int s = 0; s <= maxscore; s++)
    cnt[s] = 0;
  for (unsigned i = 0; i < n; i++)
    cnt[in[i].score]++;
  for (int s = 1; s <= maxscore; s++)
    cnt[s] += cnt[s - 1];
  for (unsigned i = n; i-- > 0;) /* descending keeps equal scores in input order */
    out[--cnt[in[i].score]] = in[i];
}

static void insertion_sort_rec(Rec *v, unsigned n) {
  for (unsigned i = 1; i < n; i++) {
    Rec r = v[i];
    unsigned j = i;
    while (j > 0 && (v[j - 1].score > r.score ||
                     (v[j - 1].score == r.score && v[j - 1].id > r.id))) {
      v[j] = v[j - 1];
      j--;
    }
    v[j] = r;
  }
}

static int is_perm(const Rec *a, const Rec *b, unsigned n) {
  long s1 = 0, s2 = 0, x1 = 0, x2 = 0;
  for (unsigned i = 0; i < n; i++) {
    s1 += a[i].score;
    s2 += b[i].score;
    x1 ^= a[i].id;
    x2 ^= b[i].id;
  }
  return s1 == s2 && x1 == x2;
}

int main(void) {
  static Rec in[NSTU], out[NSTU], ref[NSTU];
  int cnt[MAXSCORE + 1];
  unsigned seed = 424242u;
  for (unsigned i = 0; i < NSTU; i++) {
    seed = seed * 1103515245u + 12345u;
    in[i].score = (int)(seed % (MAXSCORE + 1u));
    in[i].id = (int)i;
  }

  counting_sort(out, in, NSTU, cnt, MAXSCORE);
  for (unsigned i = 0; i < NSTU; i++)
    ref[i] = in[i];
  insertion_sort_rec(ref, NSTU);

  int sorted_ok = 1, stable_ok = 1;
  for (unsigned i = 0; i + 1 < NSTU; i++) {
    if (out[i].score > out[i + 1].score)
      sorted_ok = 0;
    if (out[i].score == out[i + 1].score && out[i].id > out[i + 1].id)
      stable_ok = 0;
  }
  int same = 1;
  for (unsigned i = 0; i < NSTU; i++)
    if (out[i].score != ref[i].score || out[i].id != ref[i].id)
      same = 0;
  printf("counting sort: sorted=%d stable=%d perm=%d equals_ref=%d\n", sorted_ok,
         stable_ok, is_perm(in, out, NSTU), same);

  /* decade histogram */
  int buckets[11];
  for (int b = 0; b < 11; b++)
    buckets[b] = 0;
  for (unsigned i = 0; i < NSTU; i++)
    buckets[out[i].score / 10]++;
  printf("histogram:");
  for (int b = 0; b < 11; b++)
    printf(" %d", buckets[b]);
  printf("\n");

  /* threshold ranks: fixed cut points plus three scores drawn from the data */
  const int thresholds[] = {0, out[10].score, 50, out[20].score, 75,
                            out[30].score, 100};
  int nt = (int)(sizeof thresholds / sizeof thresholds[0]);
  for (int t = 0; t < nt; t++) {
    int below = 0, at = 0;
    for (unsigned i = 0; i < NSTU; i++) {
      if (out[i].score < thresholds[t])
        below++;
      else if (out[i].score == thresholds[t])
        at++;
    }
    printf("t=%3d below=%2d at=%2d pass=%2d\n", thresholds[t], below, at,
           NSTU - below);
  }

  /* smallest score with at least 25% / 50% / 75% of the class at or below it;
     out is sorted ascending, so #scores <= out[j] is j+1 */
  static const int pcts[3] = {25, 50, 75};
  for (int p = 0; p < 3; p++) {
    unsigned need = ((unsigned)NSTU * (unsigned)pcts[p] + 99u) / 100u;
    if (need < 1)
      need = 1;
    if (need > NSTU)
      need = NSTU;
    printf("p%d -> score %d\n", pcts[p], out[need - 1].score);
  }
  printf("top score=%d bottom score=%d\n", out[NSTU - 1].score, out[0].score);
  return 0;
}
