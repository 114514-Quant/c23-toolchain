/* fenv.c — C23 floating-point environment (7.6), x86-64 Linux.
 *
 * The environment has two hardware halves that this file keeps in step:
 *   - the SSE MXCSR, which governs binary32/binary64 arithmetic, and
 *   - the x87 control/status words, which govern long double (binary80)
 *     arithmetic: C23/CG/ISelFloat.lean lowers every f80 operation to x87
 *     fld/fstp sequences, so long double follows the x87 control word and
 *     raises its flags in the x87 status word.
 *
 * The small System V helpers in ../arch/x86_64/fenv.s (c23cc has no
 * __builtin_ia32_* builtins; no inline assembly in C, so DESIGN.md §3 is
 * respected) give access to both halves: stmxcsr/ldmxcsr for MXCSR and
 * fnstcw/fldcw/fnstsw/fnclex for the x87 words.
 *
 * Exception flags live in the union of three sources, all using the same
 * bit encoding as <fenv.h> (x87/MXCSR bits 0..5):
 *   - the live MXCSR exception bits (set by SSE arithmetic),
 *   - the live x87 status-word exception bits (set by long-double
 *     arithmetic), and
 *   - a software overlay for flags raised without a hardware FP operation
 *     (the exact-integer long-double/math routines call __c23_fenv_raise()).
 * The x87 status word cannot be written selectively, so when a subset of
 * flags is cleared the surviving x87 bits are folded into the overlay and
 * the whole x87 status word is cleared with fnclex; the union is preserved.
 */
#include <fenv.h>
#include <math.h>

void __c23_fenv_raise(int excepts);

/* Hardware access helpers, implemented in ../arch/x86_64/fenv.s (System V). */
unsigned int __c23_get_mxcsr(void);
void __c23_set_mxcsr(unsigned int v);
void __c23_fldcw(unsigned int v);
void __c23_fnclex(void);

/* The archive's __c23_fnstsw helper emits the raw opcode DF /7, which the CPU
   decodes as FISTP m64 (it stores 8 bytes over the return address) rather than
   FNSTSW m2 (opcode DD /7), so this translation unit carries its own correct
   definition, emitted with file-scope basic asm (c23cc has no fnstsw mnemonic
   and no inline-asm directives). */
__asm__(
    ".text\n"
    ".globl __c23_fenv_fnstsw\n"
    ".type __c23_fenv_fnstsw, @function\n"
    "__c23_fenv_fnstsw:\n"
    "\t.byte 221, 124, 36, 254\n"   /* fnstsw -2(%rsp): DD 7C 24 FE */
    "\tmovzwl -2(%rsp), %eax\n"
    "\tret\n"
);
unsigned int __c23_fenv_fnstsw(void);   /* x87 status word, zero-extended */
unsigned int __c23_fnstcw(void);   /* x87 control word, zero-extended */
void __c23_fnclex(void);

/* Software OR-union for flags raised without a hardware FP operation. */
static unsigned int __c23_fenv_sw;

/* MXCSR layout: bits 0..5 exception flags (IE DE ZE OE UE PE), bits 6..12
   exception masks, bits 13..14 rounding direction. */
#define MXCSR_FLAGS    0x3Fu
#define MXCSR_MASKS    0x1F80u
#define MXCSR_ROUND    0x6000u
#define MXCSR_DEFAULT  (MXCSR_MASKS)            /* all masked, round-nearest */

/* x87 control word layout: bits 0..5 exception masks, bits 8..9 precision
   control, bits 10..11 rounding direction (same encoding as FE_*). */
#define X87_RC         0x0C00u
#define X87_MASKS      0x003Fu                  /* bits 0..5 exception masks */
#define X87_CW_DEFAULT 0x037Fu                  /* extended precision, nearest, all masked */

static unsigned int mxcsr_rd(void)
{
    return __c23_get_mxcsr();
}

static void mxcsr_wr(unsigned int v)
{
    __c23_set_mxcsr(v & 0xFFFFu);
}

static unsigned int x87_cw(void)
{
    return __c23_fnstcw() & 0xFFFFu;
}

static unsigned int x87_sw(void)
{
    return __c23_fenv_fnstsw() & 0xFFFFu;
}

static void x87_load_cw(unsigned int cw)
{
    __c23_fldcw(cw & 0xFFFFu);
}

static void x87_clear_sw(void)
{
    __c23_fnclex();
}

/* The union of the live MXCSR flags, the live x87 status flags and the
   software overlay.  FE_ALL_EXCEPT masks off the denormal bit (DE) that
   <fenv.h> does not expose, and the x87-only C0..C3/TOP/ES/B bits. */
static unsigned int flags_live(void)
{
    return (mxcsr_rd() | x87_sw() | __c23_fenv_sw) & FE_ALL_EXCEPT;
}

void __c23_fenv_raise(int excepts)
{
    __c23_fenv_sw |= (unsigned int)excepts & FE_ALL_EXCEPT;
}

int feclearexcept(int excepts)
{
    unsigned int e = (unsigned int)excepts & FE_ALL_EXCEPT;
    unsigned int sw = x87_sw();
    /* fold the surviving x87 flags into the overlay before fnclex wipes
       the whole status word */
    __c23_fenv_sw = (__c23_fenv_sw | (sw & ~e)) & ~e;
    mxcsr_wr(mxcsr_rd() & ~e);
    if (sw & e)
        x87_clear_sw();
    return 0;
}

int fegetexceptflag(fexcept_t *flagp, int excepts)
{
    unsigned int v;
    if (flagp == 0)
        return 1;
    v = flags_live() & (unsigned int)excepts & FE_ALL_EXCEPT;
    flagp->__status = (unsigned short)v;
    flagp->__mxcsr = v;
    return 0;
}

int fesetexceptflag(const fexcept_t *flagp, int excepts)
{
    unsigned int e = (unsigned int)excepts & FE_ALL_EXCEPT;
    unsigned int v, sw;
    if (flagp == 0)
        return 1;
    v = (unsigned int)flagp->__status & e;
    sw = x87_sw();
    __c23_fenv_sw = ((__c23_fenv_sw | (sw & ~e)) & ~e) | v;
    mxcsr_wr((mxcsr_rd() & ~e) | v);
    if ((sw & e) & ~v)
        x87_clear_sw();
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
    return (int)(flags_live() & (unsigned int)excepts & FE_ALL_EXCEPT);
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
    default:             return 1;      /* invalid direction: unchanged */
    }
    /* MXCSR bits 13..14 and the x87 control word bits 10..11 use the same
       0/1/2/3 = nearest/downward/upward/towardzero encoding. */
    mxcsr_wr((mxcsr_rd() & ~MXCSR_ROUND) | (r << 13));
    x87_load_cw((x87_cw() & ~X87_RC) | (r << 10));
    return 0;
}

int fegetenv(fenv_t *envp)
{
    if (envp == 0)
        return 1;
    envp->__mxcsr = mxcsr_rd();
    envp->__status = (unsigned short)((x87_sw() | __c23_fenv_sw) & FE_ALL_EXCEPT);
    envp->__control = (unsigned short)x87_cw();
    return 0;
}

int fesetenv(const fenv_t *envp)
{
    if (envp == 0)
        return 1;
    if (envp == (const fenv_t *)-1) {           /* FE_DFL_ENV */
        __c23_fenv_sw = 0;
        mxcsr_wr(MXCSR_DEFAULT);
        x87_load_cw(X87_CW_DEFAULT);            /* extended precision, nearest */
        x87_clear_sw();
        return 0;
    }
    __c23_fenv_sw = (unsigned int)envp->__status & FE_ALL_EXCEPT;
    mxcsr_wr(envp->__mxcsr);
    x87_load_cw(envp->__control);               /* restore the saved x87 control word */
    x87_clear_sw();                             /* saved x87 flags live in __status now */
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
    x87_load_cw(x87_cw() | X87_MASKS);          /* mask all x87 exceptions: non-stop */
    x87_clear_sw();
    return 0;
}

int feupdateenv(const fenv_t *envp)
{
    unsigned int raised;
    if (envp == 0)
        return 1;
    raised = flags_live();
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
    modep->__control = (unsigned short)x87_cw();
    return 0;
}

int fesetmode(const femode_t *modep)
{
    if (modep == 0)
        return 1;
    if (modep == (const femode_t *)-1) {        /* FE_DFL_MODE */
        mxcsr_wr(mxcsr_rd() & ~MXCSR_ROUND);    /* round-nearest */
        x87_load_cw(x87_cw() & ~X87_RC);
        return 0;
    }
    /* restore the rounding direction only; exception flags are untouched */
    mxcsr_wr((mxcsr_rd() & ~MXCSR_ROUND) |
             ((unsigned int)modep->__mxcsr & MXCSR_ROUND));
    x87_load_cw((x87_cw() & ~X87_RC) |
                ((unsigned int)modep->__control & X87_RC));
    return 0;
}
