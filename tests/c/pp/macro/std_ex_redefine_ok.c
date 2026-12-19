// FEATURES: pp.std-examples pp.redefine
// MODE: pp
// C23 6.10.4.5 EXAMPLE 6 (valid part): benign redefinitions. White space
// (including comments) between tokens is not part of the replacement list.
#define OBJ_LIKE (1-1)
#define OBJ_LIKE /* white space */ (1-1) /* other */
#define FUNC_LIKE(a) ( a )
#define FUNC_LIKE( a )( /* note the white space */ \
                       a /* other stuff on this line
                           */ )
int a = OBJ_LIKE;
int b = FUNC_LIKE(2);
