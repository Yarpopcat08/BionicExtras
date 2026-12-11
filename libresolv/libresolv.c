#include <errno.h>
#include <netdb.h>
#include <pthread.h>

#include "libresolv.h"

static res_nquery_fn libc_res_nquery;
static android_res_nquery_fn android_nquery;
static android_res_nresult_fn android_nresult;
static pthread_once_t resolver_once = PTHREAD_ONCE_INIT;

static int query_libc(
    res_state statep,
    const char *dname,
    int ns_class,
    int ns_type,
    unsigned char *answer,
    int anslen
) {
    if (libc_res_nquery == NULL) {
        errno = ENOSYS;
        return -1;
    }
    return libc_res_nquery(statep, dname, ns_class, ns_type, answer, anslen);
}

static int query_android(
    res_state statep,
    const char *dname,
    int ns_class,
    int ns_type,
    unsigned char *answer,
    int anslen
) {
    (void)statep;

    if (android_nquery == NULL || android_nresult == NULL) {
        errno = ENOSYS;
        return -1;
    }
    if (dname == NULL || answer == NULL || anslen <= 0) {
        errno = EINVAL;
        return -1;
    }

    int fd = android_nquery(NETWORK_UNSPECIFIED, dname, ns_class, ns_type, 0);
    if (fd < 0) {
        errno = -fd;
        return -1;
    }

    int rcode;
    int result = android_nresult(fd, &rcode, answer, (size_t)anslen);
    if (result < 0) {
        errno = -result;
        return -1;
    }
    return result;
}

static void init_resolver(void) {
    pthread_once(&init_backend_once, init_backend);

    if (libc_handle != NULL) {
        libc_res_nquery =
                (res_nquery_fn)shim_load_symbol(libc_handle, "__res_nquery");
    }
    if (android_handle != NULL) {
        android_nquery =
                (android_res_nquery_fn)shim_load_symbol(android_handle, "android_res_nquery");
        android_nresult =
                (android_res_nresult_fn)shim_load_symbol(android_handle, "android_res_nresult");
    }
}

static int resolver_query(
    res_state statep,
    const char *dname,
    int ns_class,
    int ns_type,
    unsigned char *answer,
    int anslen
) {
    pthread_once(&resolver_once, init_resolver);

    if (api_level < 29) {
        return query_libc(statep, dname, ns_class, ns_type, answer, anslen);
    }
    return query_android(statep, dname, ns_class, ns_type, answer, anslen);
}

/* --- exported shim entry points ----------------------------------- */

SHIM_PUBLIC int res_nquery(
    res_state statep,
    const char *dname,
    int ns_class,
    int ns_type,
    unsigned char *answer,
    int anslen
) {
    return resolver_query(statep, dname, ns_class, ns_type, answer, anslen);
}

SHIM_PUBLIC int *__h_errno_location(void) {
    return __get_h_errno();
}
