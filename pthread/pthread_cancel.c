#include <errno.h>

#include "pthread_impl.h"

SHIM_PUBLIC int pthread_cancel(pthread_t thread) {
    shim_cancel_state_t *state;

    if (shim_cancel_request(thread) != 0) {
        return ENOMEM;
    }

    /*
     * Bionic has no way to interrupt another thread safely. Async
     * cancellation therefore takes effect at that thread's next
     * pthread_testcancel() call, just like deferred cancellation.
     */
    if (!pthread_equal(thread, pthread_self())) {
        return 0;
    }

    state = shim_cancel_state_get();
    if (state != NULL &&
        state->enabled == PTHREAD_CANCEL_ENABLE &&
        state->type == PTHREAD_CANCEL_ASYNCHRONOUS) {
        pthread_testcancel();
    }
    return 0;
}
