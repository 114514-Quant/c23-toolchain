// FEATURES: lang.type.bool
// MODE: compile
#include <stdbool.h>
_Static_assert(sizeof(bool) == 1, "bool is one byte");
_Static_assert(true == 1, "true is 1");
_Static_assert(false == 0, "false is 0");
_Static_assert(sizeof(true) == 1, "true has type bool in C23");
_Static_assert((bool)0 == false, "");
_Static_assert((bool)1 == true, "");
_Static_assert((bool)2 == true, "");
_Static_assert((bool)-1 == true, "");
_Static_assert((bool)255 == true, "");
_Static_assert(!0 == true, "");
_Static_assert(!5 == false, "");
_Static_assert((bool)0L == false, "");
_Static_assert((bool)0u == false, "");
_Static_assert((bool)(char)0 == false, "");

int main(void) { return 0; }
