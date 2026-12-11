#ifndef LIBRESOLV_H
#define LIBRESOLV_H

#include <stddef.h>
#include <stdint.h>

#include <android/multinetwork.h>

#include "../main_header.h"

/* Bionic's <resolv.h> does not expose the resolver state type. */
struct __res_state;
typedef struct __res_state *res_state;

typedef int (*res_nquery_fn)(
    res_state,
    const char *,
    int,
    int,
    unsigned char *,
    int
);

typedef int (*android_res_nquery_fn)(
    net_handle_t,
    const char *,
    int,
    int,
    uint32_t
);

typedef int (*android_res_nresult_fn)(
    int,
    int *,
    uint8_t *,
    size_t
);

SHIM_PUBLIC int res_nquery(
    res_state,
    const char *,
    int,
    int,
    unsigned char *,
    int
);

SHIM_PUBLIC int *__h_errno_location(void);

#endif // LIBRESOLV_H
