// FEATURES: lang.decl.enum lang.stmt.switch lang.func.definition
// MODE: run
// ORACLE: any
// switch over an enum with case labels and default; enums as function
// parameters and return values.
#include <stdio.h>

enum Op { OP_ADD, OP_SUB, OP_MUL = 5, OP_DIV };

static enum Op next(enum Op o) {
  switch (o) {
    case OP_ADD: return OP_SUB;
    case OP_SUB: return OP_MUL;
    case OP_MUL: return OP_DIV;
    default: return OP_ADD;
  }
}

int main(void) {
  printf("%d %d %d %d\n", next(OP_ADD), next(OP_SUB), next(OP_MUL), next(OP_DIV));
  enum Op o = OP_MUL;
  switch (o) {
    case OP_ADD: printf("add\n"); break;
    case OP_MUL: printf("mul\n"); break;
    default: printf("other\n"); break;
  }
  return 0;
}
