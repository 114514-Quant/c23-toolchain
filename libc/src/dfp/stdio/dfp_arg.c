/* dfp_arg.c — va_arg for _Decimal128 from code compiled without
 * decimal types (x86-64 SysV ABI: SSE-class 16-byte argument).
 * ap points at the va_list (an array of one save-area descriptor). */
#include <stdarg.h>
#include <stdint.h>

void __dfp_va_arg128(void *apv, void *out)
{
    va_list *ap = (va_list *)apv;
    const unsigned char *src;
    unsigned char *d = (unsigned char *)out;
    uintptr_t a;
    int i;

    if ((*ap)[0].fp_offset < 176) {
        src = (const unsigned char *)(*ap)[0].reg_save_area +
              (*ap)[0].fp_offset;
        (*ap)[0].fp_offset += 16;
    } else {
        a = (uintptr_t)(*ap)[0].overflow_arg_area;
        a = (a + 15) & ~(uintptr_t)15;
        src = (const unsigned char *)a;
        (*ap)[0].overflow_arg_area = (void *)(a + 16);
    }
    for (i = 0; i < 16; i++)
        d[i] = src[i];
}
