#include "main_header.h"

#include <android/api-level.h>
#include <dlfcn.h>
#include <errno.h>
#include <stdio.h>

int api_level;
void *libc_handle;
void *android_handle;

pthread_once_t init_backend_once = PTHREAD_ONCE_INIT;

void init_backend(void) {
    api_level = android_get_device_api_level();
    libc_handle = shim_open_library("libc.so");
    if (libc_handle == NULL) {
        return;
    }
    android_handle = shim_open_library("libandroid.so");
    if (android_handle == NULL) {
        return;
    }
}

void *shim_open_library(const char *name) {
    void *handle = dlopen(name, RTLD_NOW);
    if (handle == NULL) {
        fprintf(stderr, "[bionic_extras] dlopen %s error: %s\n", name, dlerror());
    }
    return handle;
}

void *shim_load_symbol(void *handle, const char *name) {
    dlerror();
    void *symbol = dlsym(handle, name);
    const char *error = dlerror();

    if (error != NULL) {
        fprintf(stderr, "[bionic_extras] dlsym %s: %s\n", name, error);
        return NULL;
    }
    return symbol;
}
