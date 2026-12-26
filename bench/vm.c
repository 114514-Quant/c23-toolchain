/* bench/vm.c — interpreter dispatch loop (PH2-OPT-BENCH).
 *
 * Generates a straight-line program of 64 register-to-register operations
 * from a deterministic LCG, then executes it EXEC times on a switch-based
 * interpreter.  Measures raw dispatch cost: the switch, the register file
 * and the loop-carried dependency between instructions.
 * Self-contained: only <stdio.h>/<stdint.h>.  Deterministic.
 */
#include <stdio.h>
#include <stdint.h>

#define PROG_LEN 64
#define EXEC 2000000

enum { OP_ADD, OP_ADDI, OP_SUB, OP_MUL, OP_XOR, OP_AND, OP_SHL, OP_SHR, OP_MOV };

static unsigned long long rs = 0x243F6A8885A308D3ULL;
static unsigned int rnd(void) {
  rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
  return (unsigned int)(rs >> 33);
}

int main(void) {
  unsigned char op[PROG_LEN], rd[PROG_LEN], ra[PROG_LEN];
  unsigned int imm[PROG_LEN];
  unsigned int seed = 0x12345678u;
  for (int i = 0; i < PROG_LEN; i++) {
    op[i] = (unsigned char)(rnd() % 9u);
    rd[i] = (unsigned char)(rnd() % 8u);
    ra[i] = (unsigned char)(rnd() % 8u);
    imm[i] = rnd() % 32u;
    seed ^= rd[i] << (i % 8); /* keep the generator data-dependent */
  }

  unsigned long long ck = 0;
  unsigned int reg[8];
  for (int ex = 0; ex < EXEC; ex++) {
    for (int r = 0; r < 8; r++) reg[r] = seed + (unsigned int)ex * 31u + (unsigned int)r;
    for (int pc = 0; pc < PROG_LEN; pc++) {
      unsigned int x = reg[ra[pc]];
      switch (op[pc]) {
      case OP_ADD: reg[rd[pc]] += x; break;
      case OP_ADDI: reg[rd[pc]] += x + imm[pc]; break;
      case OP_SUB: reg[rd[pc]] -= x; break;
      case OP_MUL: reg[rd[pc]] *= x | 1u; break;
      case OP_XOR: reg[rd[pc]] ^= x; break;
      case OP_AND: reg[rd[pc]] &= x; break;
      case OP_SHL: reg[rd[pc]] = (reg[rd[pc]] << (x % 15u)) | 1u; break;
      case OP_SHR: reg[rd[pc]] = (reg[rd[pc]] >> (x % 15u)) | 0x80000000u; break;
      default: reg[rd[pc]] = x; break;
      }
    }
    ck = ck * 0x100000001B3ULL + reg[0] + reg[7] * 3ULL;
  }

  printf("vm %d ops x %d\n", PROG_LEN, EXEC);
  printf("CHECK: %llu\n", ck);
  return 0;
}
