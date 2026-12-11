#ifndef PTHREAD_IMPL_H
#define PTHREAD_IMPL_H

#include "../main_header.h"

#include <pthread.h>

/*
 * Bionic does not provide any pthread cancellation API or constants.
 * Keep the POSIX values here so the shim has a single definition.
 */
#ifndef PTHREAD_CANCELED
#define PTHREAD_CANCELED ((void *)-1)
#endif

#ifndef PTHREAD_CANCEL_ENABLE
#define PTHREAD_CANCEL_ENABLE 0
#define PTHREAD_CANCEL_DISABLE 1
#endif

#ifndef PTHREAD_CANCEL_DEFERRED
#define PTHREAD_CANCEL_DEFERRED 0
#define PTHREAD_CANCEL_ASYNCHRONOUS 1
#endif

typedef struct shim_cancel_state {
    pthread_t thread;
    int type;
    int enabled;
    int pending;
    struct shim_cancel_state *next;
} shim_cancel_state_t;

/*
 * Cancellation state core, implemented in pthread_testcancel.c.
 * shim_cancel_state_get() returns the calling thread's state, creating it if
 * necessary. shim_cancel_request() marks another thread as pending cancel.
 */
SHIM_LOCAL shim_cancel_state_t *shim_cancel_state_get(void);
SHIM_LOCAL int shim_cancel_request(pthread_t thread);

SHIM_PUBLIC int pthread_setcancelstate(int new_state, int *old_state);
SHIM_PUBLIC int pthread_setcanceltype(int new_type, int *old_type);
SHIM_PUBLIC int pthread_cancel(pthread_t thread);
SHIM_PUBLIC void pthread_testcancel(void);

#endif // PTHREAD_IMPL_H
