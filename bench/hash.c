/* bench/hash.c — open-addressing hash table (PH2-OPT-BENCH).
 *
 * Inserts KEYS generated words into an open-addressing table (linear
 * probing, FNV-1a hashing) and then looks them all up again plus a failed
 * lookup per key.  Exercises integer hashing, probing loops and random
 * memory access.
 * Self-contained: only <stdio.h>/<stdlib.h>/<stdint.h>.  Deterministic.
 * Output: one line "CHECK: <u64>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define LOG_CAP 22
#define CAP (1u << LOG_CAP)
#define KEYS 3000000u

static unsigned long long rs = 0x243F6A8885A308D3ULL;
static unsigned int rnd(void) {
  rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
  return (unsigned int)(rs >> 33);
}

static uint32_t fnva(uint32_t k) {
  uint32_t h = 2166136261u;
  for (int i = 0; i < 4; i++) {
    h ^= (unsigned char)(k >> (i * 8));
    h *= 16777619u;
  }
  return h;
}

int main(void) {
  uint32_t *slot_key = malloc(CAP * sizeof(uint32_t));
  uint32_t *slot_val = malloc(CAP * sizeof(uint32_t));
  uint32_t *keys = malloc(KEYS * sizeof(uint32_t));
  if (!slot_key || !slot_val || !keys) { puts("hash: OOM"); return 1; }
  for (unsigned int i = 0; i < CAP; i++) slot_key[i] = 0xFFFFFFFFu; /* empty */

  unsigned long long insert_probes = 0;
  for (unsigned int i = 0; i < KEYS; i++) {
    uint32_t k = rnd() | 1u; /* never the empty mark */
    keys[i] = k;
    uint32_t h = fnva(k);
    uint32_t mask = CAP - 1u;
    uint32_t idx = h & mask;
    while (slot_key[idx] != 0xFFFFFFFFu && slot_key[idx] != k) {
      idx = (idx + 1) & mask;
      insert_probes++;
    }
    slot_key[idx] = k;
    slot_val[idx] = k * 2654435761u;
  }

  unsigned long long found_sum = 0, lookup_probes = 0;
  for (unsigned int i = 0; i < KEYS; i++) {
    uint32_t mask = CAP - 1u;
    uint32_t idx = fnva(keys[i]) & mask;
    while (slot_key[idx] != keys[i]) {
      idx = (idx + 1) & mask;
      lookup_probes++;
    }
    found_sum += slot_val[idx];
    /* one guaranteed-missing lookup */
    uint32_t miss = keys[i] ^ 0x80000000u;
    if (miss == 0xFFFFFFFFu) miss = 0x7FFFFFFFu;
    uint32_t j = fnva(miss) & mask;
    while (slot_key[j] != 0xFFFFFFFFu && slot_key[j] != miss) {
      j = (j + 1) & mask;
      lookup_probes++;
    }
  }

  printf("hash table %u keys, 2^%u slots\n", KEYS, LOG_CAP);
  printf("CHECK: %llu\n", found_sum + insert_probes + lookup_probes);
  free(slot_key); free(slot_val); free(keys);
  return 0;
}
