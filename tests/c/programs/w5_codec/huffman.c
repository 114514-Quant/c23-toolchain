// huffman.c -- Huffman coding with a full encode and decode round trip.
//
// Counts character frequencies, builds a Huffman tree with an O(n^2)
// two-smallest selection over an array of nodes, derives a prefix-free
// code for every character, encodes a paragraph into a bit string, and
// decodes the bit string back. The decoder walks the tree bit by bit
// and must land exactly on a symbol boundary when the bits run out.

// FEATURES: lang.prog.sort lang.decl.struct lang.func.recursion
// FEATURES: lang.expr.bitwise lang.stmt.for lang.decl.array-declarator
// MODE: run
// EXIT: 0
// ORACLE: any
#include <string.h>
#include <stdio.h>

#define MAXSYM 256
#define MAXNODES 512
#define MAXBITS 320

typedef struct {
  int weight;
  int left, right; /* -1 for leaves */
  int ch;          /* symbol, valid for leaves */
} Node;

static Node nodes[MAXNODES];
static int node_count;
static char codes[MAXSYM][MAXBITS];
static int code_len[MAXSYM];

static int build_tree(const int freq[MAXSYM]) {
  int active[MAXSYM];
  int na = 0;
  for (int c = 0; c < MAXSYM; c++) {
    if (freq[c] > 0) {
      nodes[node_count].weight = freq[c];
      nodes[node_count].left = -1;
      nodes[node_count].right = -1;
      nodes[node_count].ch = c;
      active[na++] = node_count++;
    }
  }
  while (na > 1) {
    int a = 0, b = 1;
    if (nodes[active[b]].weight < nodes[active[a]].weight) {
      int t = a;
      a = b;
      b = t;
    }
    for (int i = 2; i < na; i++) {
      if (nodes[active[i]].weight < nodes[active[a]].weight) {
        b = a;
        a = i;
      } else if (nodes[active[i]].weight < nodes[active[b]].weight) {
        b = i;
      }
    }
    int pa = active[a], pb = active[b];
    nodes[node_count].weight = nodes[pa].weight + nodes[pb].weight;
    nodes[node_count].left = pa;
    nodes[node_count].right = pb;
    nodes[node_count].ch = -1;
    if (a > b) {
      int t = a;
      a = b;
      b = t;
    }
    active[a] = node_count;
    active[b] = active[na - 1];
    na--;
    node_count++;
  }
  return na == 1 ? active[0] : -1;
}

static void walk(int id, char *buf, int depth) {
  const Node *n = &nodes[id];
  if (n->left < 0) {
    for (int i = 0; i < depth; i++)
      codes[n->ch][i] = buf[i];
    codes[n->ch][depth] = '\0';
    code_len[n->ch] = depth;
    return;
  }
  buf[depth] = '0';
  walk(n->left, buf, depth + 1);
  buf[depth] = '1';
  walk(n->right, buf, depth + 1);
}

static void show_char(int c) {
  if (c >= 32 && c < 127)
    printf("'%c'", c);
  else
    printf("<%02X>", (unsigned)c);
}

static int run_case(const char *text) {
  int freq[MAXSYM] = {0};
  size_t n = strlen(text);
  for (size_t i = 0; i < n; i++)
    freq[(unsigned char)text[i]]++;

  node_count = 0;
  int root = build_tree(freq);
  if (root < 0)
    return 0;
  char buf[MAXBITS];
  walk(root, buf, 0);

  /* code table sorted by frequency (desc), then symbol (asc) */
  int syms[MAXSYM], ns = 0;
  for (int c = 0; c < MAXSYM; c++)
    if (freq[c] > 0)
      syms[ns++] = c;
  for (int i = 0; i < ns; i++)
    for (int j = i + 1; j < ns; j++)
      if (freq[syms[j]] > freq[syms[i]] ||
          (freq[syms[j]] == freq[syms[i]] && syms[j] < syms[i])) {
        int t = syms[i];
        syms[i] = syms[j];
        syms[j] = t;
      }
  printf("code table for a %zu byte text\n", n);
  for (int i = 0; i < ns; i++) {
    int c = syms[i];
    printf("  ");
    show_char(c);
    printf(" x %3d  %s\n", freq[c], codes[c]);
  }

  /* encode */
  static char bits[1 << 16];
  size_t nb = 0;
  for (size_t i = 0; i < n; i++) {
    const char *code = codes[(unsigned char)text[i]];
    for (int k = 0; code[k]; k++)
      bits[nb++] = code[k];
  }

  /* decode */
  static char out[1 << 16];
  size_t no = 0;
  int id = root, ok = 1;
  for (size_t i = 0; i < nb && ok; i++) {
    id = bits[i] == '0' ? nodes[id].left : nodes[id].right;
    if (id < 0) {
      ok = 0;
      break;
    }
    if (nodes[id].ch >= 0) {
      out[no++] = (char)nodes[id].ch;
      id = root;
    }
  }
  if (id != root)
    ok = 0;
  int match = ok && no == n && memcmp(out, text, no) == 0;
  printf("encoding: %zu bits (%zu bytes) for %zu bits of input, %u%%\n", nb,
         (nb + 7) / 8, 8 * n, (unsigned)(100 * nb / (8 * n)));
  printf("decode: %s\n", match ? "ok" : "BAD");
  return match;
}

int main(void) {
  static const char *texts[] = {
      "huffman coding gives frequent characters short codes and rare "
      "characters long codes, so this paragraph squeezes into fewer bits",
      "mississippi river",
  };
  int ok = 0;
  for (int i = 0; i < 2; i++) {
    printf("case %d\n", i + 1);
    if (run_case(texts[i]))
      ok++;
  }
  printf("huffman: %d/2 cases %s\n", ok, ok == 2 ? "passed" : "FAILED");
  return ok == 2 ? 0 : 1;
}
