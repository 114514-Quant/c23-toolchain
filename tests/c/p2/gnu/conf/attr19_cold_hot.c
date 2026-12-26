// FEATURES: lang.gnu.attr-misc lang.gnu.attribute
// MODE: compile
__attribute__((cold)) int cold_fn(int x) { return x; }
__attribute__((hot)) int hot_fn(int x) { return x; }
__attribute__((noinline)) int noin(int x) { return x + 1; }
__attribute__((always_inline)) int alin(int x) { return x + 2; }
__attribute__((const)) int purefn(int x) { return x * 3; }
__attribute__((pure)) int readcfg(void) { return 7; }
int main(void) { return cold_fn(1) + hot_fn(2) + noin(3) + alin(4) + purefn(5) + readcfg(); }
