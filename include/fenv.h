/* fenv.h — C23 floating-point environment (x86-64 Linux, SSE2 + x87). Specification header.
 *
 * Target decisions (docs/DESIGN.md §2): IEEE binary32/binary64 via SSE2, 80-bit
 * extended long double via x87.  The floating-point environment therefore has two
 * halves: the x87 status/control words and the SSE MXCSR.  Both are represented.
 *
 * Exception bits (same encoding in the x87 status word and in MXCSR bits 0..5):
 *   IE 0x01 invalid, ZE 0x04 divide-by-zero, OE 0x08 overflow,
 *   UE 0x10 underflow, PE 0x20 inexact.  (DE 0x02 denormal is not exposed.)
 * Rounding direction (x87 control word bits 10-11 / MXCSR bits 13-14):
 *   0 nearest, 1 downward, 2 upward, 3 towardzero.
 */
#ifndef _C23_FENV_H
#define _C23_FENV_H

/* Exception bits. */
#define FE_INVALID    0x01
#define FE_DIVBYZERO  0x04
#define FE_OVERFLOW   0x08
#define FE_UNDERFLOW  0x10
#define FE_INEXACT    0x20
#define FE_ALL_EXCEPT 0x3D

/* Rounding directions. */
#define FE_TONEAREST    0x0000
#define FE_DOWNWARD     0x0400
#define FE_UPWARD       0x0800
#define FE_TOWARDZERO   0x0C00

/* Default environment / mode handles (never valid object addresses). */
/* Decimal floating rounding modes (C23 7.6; U3/D3, FIX-P2-MAN102).  The values
 * are the libc decimal runtime's thread-local mode (libc/src/dfp/dfp_bid.h). */
#ifdef __DEC32_MANT_DIG__
#define FE_DEC_TONEAREST           0
#define FE_DEC_DOWNWARD            1
#define FE_DEC_UPWARD              2
#define FE_DEC_TOWARDZERO          3
#define FE_DEC_TONEARESTFROMZERO   4
#endif

#define FE_DFL_ENV   ((const fenv_t *) -1)
#define FE_DFL_MODE  ((const femode_t *) -1)

/* Full floating-point environment: x87 control word, x87 status word and MXCSR.
 * Layout follows the conventional x86-64 environment image: x87 control word at
 * offset 0, x87 status word at offset 4, SSE MXCSR at offset 28, followed by
 * reserved space (48 bytes total). */
typedef struct {
  unsigned short __control;   /* x87 control word (rounding + exception masks) */
  unsigned short __pad1;
  unsigned short __status;    /* x87 status word (exception flags) */
  unsigned short __pad2;
  unsigned short __pad3;
  unsigned short __pad4;
  unsigned short __pad5;
  unsigned short __pad6;
  unsigned short __pad7;
  unsigned short __pad8;
  unsigned short __pad9;
  unsigned short __pad10;
  unsigned short __pad11;
  unsigned short __pad12;
  unsigned int   __mxcsr;     /* SSE2 control/status */
  unsigned char  __reserved[16];
} fenv_t;

/* Rounding-mode-only environment (C23 fegetmode/fesetmode). */
typedef struct {
  unsigned short __control;   /* x87 control word */
  unsigned short __pad;
  unsigned int   __mxcsr;     /* SSE2 control bits */
} femode_t;

/* Exception flags: x87 status flags plus MXCSR flags. */
typedef struct {
  unsigned short __status;
  unsigned short __pad;
  unsigned int   __mxcsr;
} fexcept_t;

#ifdef __cplusplus
extern "C" {
#endif

int feclearexcept(int __excepts);
int fegetexceptflag(fexcept_t *__flagp, int __excepts);
int fesetexceptflag(const fexcept_t *__flagp, int __excepts);
int feraiseexcept(int __excepts);
int fetestexcept(int __excepts);
int fesetexcept(int __excepts);                       /* C23 */
int fetestexceptflag(const fexcept_t *__flagp, int __excepts); /* C23 */

int fegetround(void);
#ifdef __DEC32_MANT_DIG__
int fe_dec_getround(void);
int fe_dec_setround(int round);
#endif
int fesetround(int __round);

int fegetenv(fenv_t *__envp);
int fesetenv(const fenv_t *__envp);
int feholdexcept(fenv_t *__envp);
int feupdateenv(const fenv_t *__envp);

int fegetmode(femode_t *__modep);                     /* C23 */
int fesetmode(const femode_t *__modep);               /* C23 */

#ifdef __cplusplus
}
#endif

#endif /* _C23_FENV_H */
