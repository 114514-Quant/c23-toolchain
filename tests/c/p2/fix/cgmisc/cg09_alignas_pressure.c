// cg09: high register pressure in a realigned frame: ten values stay live
// across a chain of calls while _Alignas(32) and _Alignas(64) locals are
// filled before and re-read after the calls.  Must compile at -O0, -O1 and
// -O2 (the allocator reserves a base register for the realigned frame).
// FEATURES: lang.decl.alignas
// MODE: run
#include <stdio.h>
#include <stdint.h>

static int mix(int x) { return x * 3 + 1; }

static int b32_check(char *p, int base) {
  for (int i = 0; i < 32; i++)
    if (p[i] != (char)(base + i)) return -100;
  return 0;
}

static int b64_check(char *p, int base) {
  for (int i = 0; i < 64; i++)
    if (p[i] != (char)(base + i)) return -200;
  return 0;
}

int probe(int n) {
  _Alignas(32) char b32[32];
  _Alignas(64) char b64[64];
  int v0 = n + 1, v1 = n + 2, v2 = n + 3, v3 = n + 4, v4 = n + 5;
  int v5 = n + 6, v6 = n + 7, v7 = n + 8, v8 = n + 9, v9 = n + 10;
  for (int i = 0; i < 32; i++) b32[i] = (char)(v0 + i);
  for (int i = 0; i < 64; i++) b64[i] = (char)(v1 + i);
  if ((uintptr_t)b32 % 32 != 0) return 1;
  if ((uintptr_t)b64 % 64 != 0) return 2;
  int s = mix(v0) + mix(v1) + mix(v2) + mix(v3) + mix(v4)
        + mix(v5) + mix(v6) + mix(v7) + mix(v8) + mix(v9);
  /* re-read the aligned buffers after the calls shuffled the registers */
  s += b32_check(b32, v0) + b64_check(b64, v1);
  return s == 325 ? 0 : 3;
}

int main(void) {
  int r = probe(5);
  /* mix(v) = 3v+1 over v = 6..15: 3*105 + 10 = 325 */
  printf("%d\n", r);
  return r;
}
