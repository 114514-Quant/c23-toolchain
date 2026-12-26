// FEATURES: lang.gnu.asm-extended
// ORACLE: none
// MODE: compile-fail
// a numeric %l reference that lands on a read-write output's implicit input number is
// rejected: the read-write output also occupies that number, so the first label is %l3.
int f(int x) {
  int r = 0;
  __asm__ __volatile__ goto ("jmp %l1" : "+r"(r) : "r"(x) : : done);
  return 0;
done:
  return 1;
}
