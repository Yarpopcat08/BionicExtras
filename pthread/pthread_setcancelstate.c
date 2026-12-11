#include <errno.h>

#include "pthread_impl.h"

SHIM_PUBLIC int pthread_setcancelstate(int new_state, int *old_state) {
    shim_cancel_state_t *state;

    if (new_state != PTHREAD_CANCEL_ENABLE &&
        new_state != PTHREAD_CANCEL_DISABLE) {
        return EINVAL;
    }

    state = shim_cancel_state_get();
    if (state == NULL) {
        return ENOMEM;
    }

    if (old_state != NULL) {
        *old_state = state->enabled;
    }
    state->enabled = new_state;
    return 0;
}
