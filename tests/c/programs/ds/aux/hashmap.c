#include "hashmap.h"

#include <stdlib.h>
#include <string.h>

typedef struct Entry {
  char key[16];
  int val;
  struct Entry *next;
} Entry;

struct HashMap {
  Entry **tab;
  unsigned buckets;
  unsigned size;
};

/* FNV-1a 32-bit */
static unsigned hash_str(const char *s) {
  unsigned h = 2166136261u;
  for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
    h ^= *p;
    h *= 16777619u;
  }
  return h;
}

static int key_ok(const char *k) { return strlen(k) < 16; }

HashMap *hm_create(unsigned buckets) {
  if (buckets == 0)
    buckets = 1;
  HashMap *m = malloc(sizeof *m);
  if (!m)
    exit(1);
  m->tab = calloc(buckets, sizeof *m->tab);
  if (!m->tab)
    exit(1);
  m->buckets = buckets;
  m->size = 0;
  return m;
}

static void rehash(HashMap *m) {
  unsigned nb = m->buckets * 2;
  Entry **nt = calloc(nb, sizeof *nt);
  if (!nt)
    exit(1);
  for (unsigned i = 0; i < m->buckets; i++) {
    Entry *e = m->tab[i];
    while (e) {
      Entry *nx = e->next;
      unsigned j = hash_str(e->key) % nb;
      e->next = nt[j];
      nt[j] = e;
      e = nx;
    }
  }
  free(m->tab);
  m->tab = nt;
  m->buckets = nb;
}

int hm_put(HashMap *m, const char *key, int val, int *old) {
  if (!key_ok(key))
    return 0;
  unsigned i = hash_str(key) % m->buckets;
  for (Entry *e = m->tab[i]; e; e = e->next) {
    if (strcmp(e->key, key) == 0) {
      if (old)
        *old = e->val;
      e->val = val;
      return 1;
    }
  }
  if (m->size == m->buckets) {
    rehash(m);
    i = hash_str(key) % m->buckets;
  }
  Entry *e = malloc(sizeof *e);
  if (!e)
    exit(1);
  strcpy(e->key, key);
  e->val = val;
  e->next = m->tab[i];
  m->tab[i] = e;
  m->size++;
  return 0;
}

int hm_get(const HashMap *m, const char *key, int *out) {
  if (!key_ok(key))
    return 0;
  unsigned i = hash_str(key) % m->buckets;
  for (const Entry *e = m->tab[i]; e; e = e->next) {
    if (strcmp(e->key, key) == 0) {
      *out = e->val;
      return 1;
    }
  }
  return 0;
}

int hm_remove(HashMap *m, const char *key) {
  if (!key_ok(key))
    return 0;
  unsigned i = hash_str(key) % m->buckets;
  Entry **pp = &m->tab[i];
  while (*pp) {
    if (strcmp((*pp)->key, key) == 0) {
      Entry *dead = *pp;
      *pp = dead->next;
      free(dead);
      m->size--;
      return 1;
    }
    pp = &(*pp)->next;
  }
  return 0;
}

unsigned hm_size(const HashMap *m) { return m->size; }

unsigned hm_buckets(const HashMap *m) { return m->buckets; }

void hm_free(HashMap *m) {
  for (unsigned i = 0; i < m->buckets; i++) {
    Entry *e = m->tab[i];
    while (e) {
      Entry *nx = e->next;
      free(e);
      e = nx;
    }
  }
  free(m->tab);
  free(m);
}
