// FEATURES: pp.va-opt pp.va-args
// MODE: run
#include <stdio.h>
#define LOG(fmt, ...) printf(fmt __VA_OPT__(,) __VA_ARGS__)
int main(void) {
  LOG("%d-%d\n", 1, 2);
  LOG("done\n");
  return 0;
}
