/*
This part was based on the code from musl libc

musl as a whole is licensed under the following standard MIT license:

----------------------------------------------------------------------
Copyright © 2005-2014 Rich Felker, et al.

Permission is hereby granted, free of charge, to any person obtaining
        a copy of this software and associated documentation files (the
"Software"), to deal in the Software without restriction, including
        without limitation the rights to use, copy, modify, merge, publish,
distribute, sublicense, and/or sell copies of the Software, and to
        permit persons to whom the Software is furnished to do so, subject to
the following conditions:

The above copyright notice and this permission notice shall be
included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
        CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
        TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
        SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
----------------------------------------------------------------------
*/
#include <errno.h>
#include <stdlib.h>

#include "pthread_impl.h"

/*
 * Bionic does not implement pthread cancellation at all, so the state that
 * musl keeps in its struct pthread has to live in the shim instead.
 *
 * States are kept in a global list so pthread_cancel() can find another
 * thread's state. Each thread also caches its own state in a pthread key,
 * which lets pthread_testcancel() avoid the lock on the hot path.
 */
static pthread_mutex_t cancel_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_once_t cancel_key_once = PTHREAD_ONCE_INIT;
static pthread_key_t cancel_key;
static int cancel_key_ready;
static shim_cancel_state_t *cancel_states;

static void cancel_state_destroy(void *value) {
    shim_cancel_state_t *state = value;
    shim_cancel_state_t **link;

    pthread_mutex_lock(&cancel_lock);
    link = &cancel_states;
    while (*link != NULL && *link != state) {
        link = &(*link)->next;
    }
    if (*link == state) {
        *link = state->next;
    }
    pthread_mutex_unlock(&cancel_lock);

    free(state);
}

static void cancel_key_init(void) {
    cancel_key_ready = pthread_key_create(&cancel_key, cancel_state_destroy) == 0;
}

static shim_cancel_state_t *cancel_state_find_locked(pthread_t thread) {
    shim_cancel_state_t *state;

    for (state = cancel_states; state != NULL; state = state->next) {
        if (pthread_equal(state->thread, thread)) {
            return state;
        }
    }
    return NULL;
}

static shim_cancel_state_t *cancel_state_create_locked(pthread_t thread) {
    shim_cancel_state_t *state = calloc(1, sizeof(*state));
    if (state == NULL) {
        return NULL;
    }

    state->thread = thread;
    state->type = PTHREAD_CANCEL_DEFERRED;
    state->enabled = PTHREAD_CANCEL_ENABLE;
    state->next = cancel_states;
    cancel_states = state;
    return state;
}

shim_cancel_state_t *shim_cancel_state_get(void) {
    shim_cancel_state_t *state;
    pthread_t self;

    pthread_once(&cancel_key_once, cancel_key_init);

    if (cancel_key_ready) {
        state = pthread_getspecific(cancel_key);
        if (state != NULL) {
            return state;
        }
    }

    self = pthread_self();

    pthread_mutex_lock(&cancel_lock);
    state = cancel_state_find_locked(self);
    if (state == NULL) {
        state = cancel_state_create_locked(self);
    }
    if (state != NULL && cancel_key_ready) {
        pthread_setspecific(cancel_key, state);
    }
    pthread_mutex_unlock(&cancel_lock);

    return state;
}

int shim_cancel_request(pthread_t thread) {
    shim_cancel_state_t *state;

    pthread_mutex_lock(&cancel_lock);
    state = cancel_state_find_locked(thread);
    if (state == NULL) {
        state = cancel_state_create_locked(thread);
    }
    if (state != NULL) {
        __atomic_store_n(&state->pending, 1, __ATOMIC_RELEASE);
    }
    pthread_mutex_unlock(&cancel_lock);

    return state != NULL ? 0 : ENOMEM;
}

SHIM_PUBLIC void pthread_testcancel(void) {
    shim_cancel_state_t *state = shim_cancel_state_get();
    if (state == NULL) {
        return;
    }

    if (__atomic_load_n(&state->pending, __ATOMIC_ACQUIRE) != 0 &&
        state->enabled == PTHREAD_CANCEL_ENABLE) {
        state->enabled = PTHREAD_CANCEL_DISABLE;
        __atomic_store_n(&state->pending, 0, __ATOMIC_RELEASE);
        pthread_exit(PTHREAD_CANCELED);
    }
}
