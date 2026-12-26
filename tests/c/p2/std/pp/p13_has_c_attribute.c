// FEATURES: pp.has-c-attribute
// MODE: pp
// ORACLE: none
int f(void) {
#if __has_c_attribute(nodiscard)
  return 1;
#else
  return 0;
#endif
}
#if __has_c_attribute(not_an_attribute)
int bad = 1;
#endif
