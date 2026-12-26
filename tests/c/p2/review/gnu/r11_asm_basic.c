// FEATURES: lang.gnu.asm-basic
/* r11: basic asm — statements are emitted verbatim; file-scope asm is appended to the
   assembly.  (The %= escape is covered by r12 in extended asm; clang does not expand it in
   basic asm, GCC does.) */
__asm__ ("asm_marker:\n\tnop\n");

int main(void) {
  __asm__ ("nop");
  __asm__ volatile ("nop\n\tnop");
  __asm__ ("asm_local:\n\tnop");
  return 0;
}
