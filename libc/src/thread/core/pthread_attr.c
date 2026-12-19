/* pthread_attr.c — thread attribute objects (PH2-PTHREAD-CORE).
 *
 * pthread_attr_t is `long __l[7]`, viewed here as struct attr_view
 * (pthread_impl.h): [0] = stack size, [1] = detach state. pthread_attr_init
 * writes the defaults explicitly; an all-zero object therefore behaves the
 * same as an initialised one (stack size 0 = default, joinable).
 */
#include <errno.h>
#include <pthread.h>
#include "pthread_impl.h"

int pthread_attr_init(pthread_attr_t *attr)
{
	struct attr_view *av = (struct attr_view *)attr;
	av->stacksize = 0; /* = PTHREAD_DEFAULT_STACK in pthread_create */
	av->detach = PTHREAD_CREATE_JOINABLE;
	for (int i = 0; i < 5; i++)
		av->pad[i] = 0;
	return 0;
}

int pthread_attr_destroy(pthread_attr_t *attr)
{
	(void)attr;
	return 0;
}

int pthread_attr_setdetachstate(pthread_attr_t *attr, int detachstate)
{
	struct attr_view *av = (struct attr_view *)attr;
	if (detachstate != PTHREAD_CREATE_JOINABLE &&
	    detachstate != PTHREAD_CREATE_DETACHED)
		return EINVAL;
	av->detach = detachstate;
	return 0;
}

int pthread_attr_getdetachstate(const pthread_attr_t *attr, int *detachstate)
{
	const struct attr_view *av = (const struct attr_view *)attr;
	*detachstate = (int)av->detach;
	return 0;
}

int pthread_attr_setstacksize(pthread_attr_t *attr, size_t stacksize)
{
	struct attr_view *av = (struct attr_view *)attr;
	if (stacksize < PTHREAD_STACK_MIN)
		return EINVAL;
	av->stacksize = stacksize;
	return 0;
}

int pthread_attr_getstacksize(const pthread_attr_t *restrict attr,
                              size_t *restrict stacksize)
{
	const struct attr_view *av = (const struct attr_view *)attr;
	*stacksize = av->stacksize;
	return 0;
}
