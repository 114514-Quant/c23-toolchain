// FEATURES: pp.include-angle
// MODE: compile-fail
// C23 6.10.2: a failed <...> header search is diagnosed
#define W5_HDR <w5_definitely_missing_header.h>
#include W5_HDR
int main(void){return 0;}
