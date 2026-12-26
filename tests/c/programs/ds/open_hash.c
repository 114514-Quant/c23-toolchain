// FEATURES: lang.prog.data-structures lang.decl.array-declarator lang.expr.subscript lang.stmt.for
// MODE: run
// EXIT: 0
// ORACLE: any
// Open addressing hash table (linear probing) with tombstones and probe counting.
#include <stdio.h>

#define CAP 11

enum { EMPTY = 0, USED = 1, DEAD = 2 };

static int key_tab[CAP];
static unsigned char state[CAP];

static int h(int key) {
  int v = key % CAP;
  return v < 0 ? v + CAP : v;
}

/* linear probing insert; returns slot index, or -1 if the table is full */
static int insert(int key) {
  int i = h(key);
  for (unsigned probes = 0; probes < CAP; probes++) {
    if (state[i] != USED) {
      key_tab[i] = key;
      state[i] = USED;
      return i;
    }
    i = (i + 1) % CAP;
  }
  return -1;
}

/* returns number of probes on success (>=1), 0 if absent, -1 if full */
static int lookup(int key) {
  int i = h(key);
  for (unsigned probes = 1; probes <= CAP; probes++) {
    if (state[i] == EMPTY)
      return 0;
    if (state[i] == USED && key_tab[i] == key)
      return (int)probes;
    i = (i + 1) % CAP;
  }
  return -1;
}

/* returns 1 if removed, 0 if absent */
static int remove_key(int key) {
  int i = h(key);
  for (unsigned probes = 0; probes < CAP; probes++) {
    if (state[i] == EMPTY)
      return 0;
    if (state[i] == USED && key_tab[i] == key) {
      state[i] = DEAD;
      return 1;
    }
    i = (i + 1) % CAP;
  }
  return 0;
}

int main(void) {
  static const int keys[6] = {22, 1, 13, 5, 24, 36};
  for (unsigned i = 0; i < 6; i++)
    printf("insert %d -> slot %d\n", keys[i], insert(keys[i]));

  printf("lookup 24 probes=%d\n", lookup(24));
  printf("lookup 5 probes=%d\n", lookup(5));
  printf("lookup 7 found=%d\n", lookup(7) != 0);

  printf("remove 13 -> %d\n", remove_key(13));
  printf("remove 13 again -> %d\n", remove_key(13));
  printf("lookup 24 after tombstone probes=%d\n", lookup(24));
  printf("insert 47 -> slot %d\n", insert(47));
  printf("insert 35 -> slot %d (reuses tombstone)\n", insert(35));
  printf("lookup 35 probes=%d\n", lookup(35));

  for (int i = 0; i < CAP; i++) {
    if (state[i] == USED)
      printf("tab[%d]=%d\n", i, key_tab[i]);
    else if (state[i] == DEAD)
      printf("tab[%d]=T\n", i);
    else
      printf("tab[%d]=.\n", i);
  }
  return 0;
}
