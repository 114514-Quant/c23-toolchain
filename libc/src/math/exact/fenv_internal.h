/* fenv_internal.h — internal contract between <fenv.h> and the math routines.
 *
 * The floating-point environment is maintained in software (see the note in
 * fenv.c): the exception flags and the rounding mode are plain static state.
 * Math routines that must raise IEEE 754 exceptions call __c23_fenv_raise();
 * routines that honour the rounding mode call __c23_fenv_getround().
 */
#ifndef C23_FENV_INTERNAL_H
#define C23_FENV_INTERNAL_H

/* Set the given FE_* exception flags (they are OR-ed into the state). */
void __c23_fenv_raise(int excepts);

/* Current rounding direction: FE_TONEAREST / FE_UPWARD / FE_DOWNWARD /
 * FE_TOWARDZERO. */
int __c23_fenv_getround(void);

#endif
