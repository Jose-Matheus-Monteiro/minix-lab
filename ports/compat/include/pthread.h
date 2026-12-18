/*
 * pthread.h - POSIX threads on MINIX 3, on top of the native libmthread.
 *
 * MINIX has no libpthread. The base X11 libraries (libX11, libxcb) call
 * pthread_* and get them from libmthread, so anything linked with them must
 * use the same implementation: mixing in GNU pth's libpthread crashes inside
 * XOpenDisplay(). libmthread exposes the core API when _MTHREADIFY_PTHREADS
 * is defined; this header adds the constants and functions it lacks.
 * The extra functions are minimal and meant for programs, like FOX/Xfe, that
 * do not depend on cancellation, priorities or recursive mutexes.
 */
#ifndef _MINIX_COMPAT_PTHREAD_H
#define _MINIX_COMPAT_PTHREAD_H

#define _MTHREADIFY_PTHREADS 1
#include <minix/mthread.h>
#include <errno.h>
#include <time.h>
#include <sys/time.h>

#define PTHREAD_CREATE_JOINABLE   MTHREAD_CREATE_JOINABLE
#define PTHREAD_CREATE_DETACHED   MTHREAD_CREATE_DETACHED
#define PTHREAD_STACK_MIN         MTHREAD_STACK_MIN
#define PTHREAD_INHERIT_SCHED     0
#define PTHREAD_EXPLICIT_SCHED    1
#define PTHREAD_CANCEL_ENABLE     0
#define PTHREAD_CANCEL_DISABLE    1
#define PTHREAD_CANCEL_DEFERRED   0
#define PTHREAD_CANCEL_ASYNCHRONOUS 1
/* mthread.h already defines PTHREAD_MUTEX_RECURSIVE and the
 * pthread_mutexattr_*() macros (settype always fails with EINVAL). */
#ifndef PTHREAD_MUTEX_NORMAL
#define PTHREAD_MUTEX_NORMAL      0
#endif
#ifndef PTHREAD_MUTEX_DEFAULT
#define PTHREAD_MUTEX_DEFAULT     0
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Scheduling attributes: MINIX threads have no priorities. */
static inline int pthread_attr_setinheritsched(pthread_attr_t *a, int i)
{ (void)a; (void)i; return 0; }

/* Cancellation is not supported by libmthread. */
static inline int pthread_cancel(pthread_t t)
{ (void)t; return ENOTSUP; }
static inline int pthread_setcancelstate(int s, int *old)
{ (void)s; if (old) *old = PTHREAD_CANCEL_ENABLE; return 0; }
static inline int pthread_setcanceltype(int t, int *old)
{ (void)t; if (old) *old = PTHREAD_CANCEL_DEFERRED; return 0; }

/*
 * Timed wait: libmthread has no timed condition wait. Release the mutex,
 * sleep briefly (or until the deadline) and report a timeout. POSIX allows
 * spurious wakeups, so correct callers re-check their predicate in a loop.
 */
static inline int pthread_cond_timedwait(pthread_cond_t *c, pthread_mutex_t *m,
    const struct timespec *abstime)
{
	struct timeval now;
	struct timespec nap;
	long long left_ns;

	(void)c;
	gettimeofday(&now, NULL);
	left_ns = (long long)(abstime->tv_sec - now.tv_sec) * 1000000000LL +
	    (abstime->tv_nsec - now.tv_usec * 1000LL);
	if (left_ns > 10000000LL) left_ns = 10000000LL;	/* at most 10 ms */
	pthread_mutex_unlock(m);
	if (left_ns > 0) {
		nap.tv_sec = 0;
		nap.tv_nsec = (long)left_ns;
		nanosleep(&nap, NULL);
	} else {
		mthread_yield();
	}
	pthread_mutex_lock(m);
	return ETIMEDOUT;
}

#ifdef __cplusplus
}
#endif

#endif /* _MINIX_COMPAT_PTHREAD_H */
