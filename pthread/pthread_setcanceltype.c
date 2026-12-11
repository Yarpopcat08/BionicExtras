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

#include "pthread_impl.h"

SHIM_PUBLIC int pthread_setcanceltype(int new_type, int *old_type) {
    shim_cancel_state_t *state;

    if (new_type != PTHREAD_CANCEL_DEFERRED &&
        new_type != PTHREAD_CANCEL_ASYNCHRONOUS) {
        return EINVAL;
    }

    state = shim_cancel_state_get();
    if (state == NULL) {
        return ENOMEM;
    }

    if (old_type != NULL) {
        *old_type = state->type;
    }
    state->type = new_type;

    if (new_type == PTHREAD_CANCEL_ASYNCHRONOUS) {
        pthread_testcancel();
    }
    return 0;
}
