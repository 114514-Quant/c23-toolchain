/* bench/tree.c — linked list and binary search tree (PH2-OPT-BENCH).
 *
 * Builds a BST from LCG-generated words (pointer-chasing inserts, in-order
 * traversal) and a singly-linked list that is reversed and summed.
 * Exercises allocation, pointer chasing and cache-miss-heavy traversal.
 * Self-contained.  Deterministic.  Output: one line "CHECK: <u64>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define NNODES 1200000u

typedef struct node node;
struct node {
  uint32_t key;
  node *left, *right;
};

typedef struct lnk lnk;
struct lnk {
  uint32_t val;
  lnk *next;
};

static unsigned long long rs = 0x243F6A8885A308D3ULL;
static unsigned int rnd(void) {
  rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
  return (unsigned int)(rs >> 33);
}

static node *bst_insert(node *root, uint32_t key, node *fresh) {
  fresh->key = key;
  fresh->left = fresh->right = NULL;
  if (!root) return fresh;
  node *cur = root;
  for (;;) {
    if (key < cur->key) {
      if (!cur->left) { cur->left = fresh; return root; }
      cur = cur->left;
    } else if (key > cur->key) {
      if (!cur->right) { cur->right = fresh; return root; }
      cur = cur->right;
    } else {
      return root; /* duplicate: fresh not linked in */
    }
  }
}

static unsigned long long bst_sum(const node *n) {
  if (!n) return 0;
  return bst_sum(n->left) + n->key + bst_sum(n->right);
}

static unsigned long long bst_count(const node *n) {
  if (!n) return 0;
  return 1 + bst_count(n->left) + bst_count(n->right);
}

int main(void) {
  node *nodes = malloc(NNODES * sizeof(node));
  lnk *list = malloc(NNODES * sizeof(lnk));
  if (!nodes || !list) { puts("tree: OOM"); return 1; }

  node *root = NULL;
  for (unsigned int i = 0; i < NNODES; i++) {
    node *r = bst_insert(root, rnd() | 1u, &nodes[i]);
    root = r;
  }
  unsigned long long inserted = bst_count(root);

  /* linked list: build forward, then reverse in place */
  lnk *head = NULL;
  for (unsigned int i = 0; i < NNODES; i++) {
    list[i].val = rnd();
    list[i].next = head;
    head = &list[i];
  }
  lnk *rev = NULL;
  for (lnk *p = head; p;) {
    lnk *nx = p->next;
    p->next = rev;
    rev = p;
    p = nx;
  }
  unsigned long long list_sum = 0;
  for (lnk *p = rev; p; p = p->next) list_sum += p->val;

  unsigned long long tree_sum = bst_sum(root);
  printf("tree/list %u nodes\n", NNODES);
  printf("CHECK: %llu\n", tree_sum + list_sum + inserted);
  free(nodes); free(list);
  return 0;
}
