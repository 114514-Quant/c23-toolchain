/* fenv.c — C23 floating-point environment (7.6), x86-64 Linux.
 *
 * The environment lives in the SSE MXCSR, accessed through the small System V
 * assembly helpers in ../arch/x86_64/fenv.s (c23cc has no
 * __builtin_ia32_* builtins; no inline assembly in C, so DESIGN.md §3 is
 * respected).  The x87 word is not touched: binary32/64 operations execute on
 * SSE, and the long-double routines under ../math/exact/ are exact-integer
 * software implementations that raise their flags through __c23_fenv_raise()
 * below.
 *
 * Flags are the union of the hardware MXCSR exception bits (set by SSE
 * arithmetic at runtime) and a software overlay for flags raised by the
 * exact math routines.  Both halves use the same encoding as <fenv.h>
 * (x87/MXCSR bits 0..5), so the overlay is a plain OR.
 */
#include <fenv.h>
#include <math.h>

void __c23_fenv_raise(int excepts);

/* MXCSR access helpers, implemented in ../arch/x86_64/fenv.s (System V). */
unsigned int __c23_get_mxcsr(void);
void __c23_set_mxcsr(unsigned int v);

/* MXCSR layout: bits 0..5 exception flags (IE DE ZE OE UE PE), bits 6..12
   exception masks, bits 13..14 rounding direction. */
#define MXCSR_FLAGS    0x3Fu
#define MXCSR_MASKS    0x1F80u
#define MXCSR_ROUND    0x6000u
#define MXCSR_DEFAULT  (MXCSR_MASKS)            /* all masked, round-nearest */

static unsigned int mxcsr_rd(void)
{
    return __c23_get_mxcsr();
}

static void mxcsr_wr(unsigned int v)
{
    __c23_set_mxcsr(v & 0xFFFFu);
}

/* Software OR-union for flags raised without a hardware FP operation. */
static unsigned int __c23_fenv_sw;

void __c23_fenv_raise(int excepts)
{
    __c23_fenv_sw |= (unsigned int)excepts & FE_ALL_EXCEPT;
}

int feclearexcept(int excepts)
{
    unsigned int e = (unsigned int)excepts & FE_ALL_EXCEPT;
    __c23_fenv_sw &= ~e;
    mxcsr_wr(mxcsr_rd() & ~e);
    return 0;
}

int fegetexceptflag(fexcept_t *flagp, int excepts)
{
    unsigned int v;
    if (flagp == 0)
        return 1;
    v = (mxcsr_rd() | __c23_fenv_sw) & (unsigned int)excepts & FE_ALL_EXCEPT;
    flagp->__status = (unsigned short)v;
    flagp->__mxcsr = v;
    return 0;
}

int fesetexceptflag(const fexcept_t *flagp, int excepts)
{
    unsigned int e = (unsigned int)excepts & FE_ALL_EXCEPT;
    unsigned int v;
    if (flagp == 0)
        return 1;
    v = (unsigned int)flagp->__status & e;
    __c23_fenv_sw = (__c23_fenv_sw & ~e) | v;
    mxcsr_wr((mxcsr_rd() & ~e) | v);
    return 0;
}

int fesetexcept(int excepts)
{
    unsigned int e = (unsigned int)excepts & FE_ALL_EXCEPT;
    __c23_fenv_sw |= e;
    mxcsr_wr(mxcsr_rd() | e);
    return 0;
}

int feraiseexcept(int excepts)
{
    unsigned int e = (unsigned int)excepts & FE_ALL_EXCEPT;
    /* IEC 60559: an overflowed or underflowed result is also inexact, so
       raising either of those exceptions raises FE_INEXACT as well. */
    if (e & (FE_OVERFLOW | FE_UNDERFLOW))
        e |= FE_INEXACT;
    __c23_fenv_sw |= e;
    mxcsr_wr(mxcsr_rd() | e);
    return 0;
}

int fetestexcept(int excepts)
{
    return (int)((mxcsr_rd() | __c23_fenv_sw) &
                 (unsigned int)excepts & FE_ALL_EXCEPT);
}

int __c23_fenv_getround(void)
{
    return (int)((mxcsr_rd() & MXCSR_ROUND) >> 13);   /* 0,1,2,3 */
}

int fetestexceptflag(const fexcept_t *flagp, int excepts)
{
    if (flagp == 0)
        return 1;
    return (int)((unsigned int)flagp->__status &
                 (unsigned int)excepts & FE_ALL_EXCEPT);
}

int fegetround(void)
{
    switch ((mxcsr_rd() & MXCSR_ROUND) >> 13) {
    case 1:  return FE_DOWNWARD;
    case 2:  return FE_UPWARD;
    case 3:  return FE_TOWARDZERO;
    default: return FE_TONEAREST;
    }
}

int fesetround(int round)
{
    unsigned int r;
    switch (round) {
    case FE_TONEAREST:   r = 0u;        break;
    case FE_DOWNWARD:    r = 1u;        break;
    case FE_UPWARD:      r = 2u;        break;
    case FE_TOWARDZERO:  r = 3u;        break;
    default:
        return 1;                       /* invalid direction: unchanged */
    }
    mxcsr_wr((mxcsr_rd() & ~MXCSR_ROUND) | (r << 13));
    return 0;
}

int fegetenv(fenv_t *envp)
{
    unsigned int m;
    if (envp == 0)
        return 1;
    m = mxcsr_rd();
    envp->__mxcsr = m;
    envp->__status = (unsigned short)__c23_fenv_sw;
    /* x87-style control word image: masks + rounding (informational) */
    envp->__control = (unsigned short)(((m >> 13) & 3u) << 10) |
                      (unsigned short)(m & MXCSR_FLAGS) |
                      (unsigned short)0x1F00u;
    return 0;
}

int fesetenv(const fenv_t *envp)
{
    if (envp == 0)
        return 1;
    if (envp == (const fenv_t *)-1) {           /* FE_DFL_ENV */
        __c23_fenv_sw = 0;
        mxcsr_wr(MXCSR_DEFAULT);
        return 0;
    }
    __c23_fenv_sw = (unsigned int)envp->__status & FE_ALL_EXCEPT;
    mxcsr_wr(envp->__mxcsr);
    return 0;
}

int feholdexcept(fenv_t *envp)
{
    if (envp == 0)
        return 1;
    if (fegetenv(envp) != 0)
        return 1;
    __c23_fenv_sw = 0;
    mxcsr_wr((mxcsr_rd() & ~MXCSR_FLAGS) | MXCSR_MASKS);  /* clear + non-stop */
    return 0;
}

int feupdateenv(const fenv_t *envp)
{
    unsigned int raised;
    if (envp == 0)
        return 1;
    raised = (mxcsr_rd() | __c23_fenv_sw) & FE_ALL_EXCEPT;
    if (fesetenv(envp) != 0)
        return 1;
    __c23_fenv_sw |= raised;
    mxcsr_wr(mxcsr_rd() | raised);
    return 0;
}

int fegetmode(femode_t *modep)
{
    if (modep == 0)
        return 1;
    modep->__mxcsr = mxcsr_rd();
    modep->__control = (unsigned short)(((mxcsr_rd() >> 13) & 3u) << 10);
    return 0;
}

int fesetmode(const femode_t *modep)
{
    if (modep == 0)
        return 1;
    if (modep == (const femode_t *)-1) {        /* FE_DFL_MODE */
        mxcsr_wr((mxcsr_rd() & ~MXCSR_ROUND) | MXCSR_MASKS);
        return 0;
    }
    /* restore rounding direction only; exception flags are untouched */
    mxcsr_wr((mxcsr_rd() & ~MXCSR_ROUND) |
             ((unsigned int)modep->__mxcsr & MXCSR_ROUND));
    return 0;
}
