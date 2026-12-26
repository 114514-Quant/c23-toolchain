/* FLT_ROUNDS support (C23 5.2.4.2.2; Annex F enable kit FIX-P2-MAN115, ELEC-500).
 *
 * float and double are evaluated by the SSE unit, so the dynamic rounding direction that
 * FLT_ROUNDS must report is MXCSR.RC (bits 13-14):
 *   00 to nearest -> 1, 01 downward -> 3, 10 upward -> 2, 11 toward zero -> 0.
 * fesetround keeps the x87 control word in step with MXCSR, so either source would do; MXCSR
 * is the one float/double arithmetic actually uses.
 */
unsigned int __c23_get_mxcsr(void);

int __c23_flt_rounds(void)
{
    switch ((__c23_get_mxcsr() >> 13) & 3u) {
    case 0: return 1;
    case 1: return 3;
    case 2: return 2;
    default: return 0;
    }
}
