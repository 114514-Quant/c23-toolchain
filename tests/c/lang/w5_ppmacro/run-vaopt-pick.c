// FEATURES: pp.va-opt
// MODE: run
// EXIT: 0
// __VA_OPT__ keeps the comma only when variable arguments are present.
#include <stdio.h>
#define LOG(fmt, ...) printf("[log] " fmt "\n" __VA_OPT__(,) __VA_ARGS__)
int main(void) {
  LOG("a");
  LOG("b %d", 5);
  LOG("c %d %d", 1, 2);
  return 0;
}
