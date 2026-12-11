// taken from https://github.com/brgl/uclibc-ng LGPL v2.1
#include <string.h>

#include "bionic.h"

SHIM_PUBLIC char *__xpg_basename(char *path)
{
    static const char null_or_empty[] = ".";
    char *first;
    char *last;

    first = (char *) null_or_empty;

    if (path && *path) {
        first = path;
        last = path - 1;

        do {
            if ((*path != '/') && (path > ++last)) {
                last = first = path;
            }
        } while (*++path);

        if (*first == '/') {
            last = first;
        }
        last[1] = 0;
    }

    return first;
}
