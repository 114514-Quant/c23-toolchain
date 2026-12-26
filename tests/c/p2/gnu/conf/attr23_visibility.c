// FEATURES: lang.gnu.attr-misc lang.gnu.attribute
// MODE: compile
__attribute__((visibility("hidden"))) int hid = 5;
__attribute__((visibility("default"))) int vis = 6;
__attribute__((visibility("hidden"))) int hidfn(void) { return hid; }
int main(void) { return hidfn() + vis - 11; }
