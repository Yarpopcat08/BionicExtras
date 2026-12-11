// taken from https://github.com/brgl/uclibc-ng LGPL v2.1
#include <errno.h>
#include <string.h>

#include "bionic.h"

SHIM_PUBLIC int __xpg_strerror_r(int errnum, char *strerrbuf, size_t buflen)
{
    const char *message;
    size_t message_len;

    if (strerrbuf == NULL) {
        return EINVAL;
    }
    if (buflen == 0) {
        return ERANGE;
    }

    message = strerror(errnum);
    message_len = strlen(message);

    if (message_len >= buflen) {
        memcpy(strerrbuf, message, buflen - 1);
        strerrbuf[buflen - 1] = '\0';
        return ERANGE;
    }

    memcpy(strerrbuf, message, message_len + 1);
    return 0;
}
