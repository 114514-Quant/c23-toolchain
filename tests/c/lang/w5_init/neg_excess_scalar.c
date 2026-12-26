// FEATURES: lang.init.scalar
// MODE: compile-fail
// ORACLE: gcc
// C23 6.7.10p3: the initializer shall not provide a value for an object not
// contained within the entity being initialized; a scalar holds one value.
int main(void) {
  int x = {1, 2}; /* second initializer has no object */
  return x;
}
