// FEATURES: lang.decl.attr-std lang.decl.attributes
// ORACLE: any
[[deprecated]] int old_fn(void);
[[maybe_unused]] int x = 7;
int old_fn(void) { return 1; }
int main(void) {
  return old_fn() + x == 8 ? 0 : 1;
}
