#ifndef MAIN_HEADER_H
#define MAIN_HEADER_H

#if defined(__GNUC__) || defined(__clang__)
#define SHIM_PUBLIC __attribute__((visibility("default")))
#define SHIM_LOCAL __attribute__((visibility("hidden")))
#else
#define SHIM_PUBLIC
#define SHIM_LOCAL
#endif

#include <pthread.h>

extern int api_level;
extern void *libc_handle;
extern void *android_handle;

/*
 * Process-wide one-time backend initializer.  Any shim translation unit may
 * call pthread_once(&init_backend_once, init_backend) safely; pthread_once is
 * provided by Bionic and is not overridden by this shim.
 */
extern pthread_once_t init_backend_once;

/*
 * Generic dynamic-loading helpers shared by every shim translation unit.
 * They are hidden so they never become part of the exported ABI.
 */
SHIM_LOCAL void init_backend(void);
SHIM_LOCAL void *shim_open_library(const char *name);
SHIM_LOCAL void *shim_load_symbol(void *handle, const char *name);


#endif // MAIN_HEADER_H
