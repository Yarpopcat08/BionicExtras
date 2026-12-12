#include <limits.h>
#include <locale.h>
#include <setjmp.h>
#include <stdarg.h>
#include <sys/auxv.h>
#include <time.h>

#include "bionic.h"

SHIM_PUBLIC int bcmp(const void *str1, const void *str2, size_t n)
{
    return memcmp(str1, str2, n) != 0;
}

SHIM_PUBLIC char *secure_getenv(const char *env_name)
{
    return getenv(env_name);
}

// This is a stub. This library is made with factorio in mind, where we will skip this step directly to main
// It would be very cool to implement an actual shim here, but well
// For my usecase I'm almost always going to be dlopen'ing binaries
SHIM_PUBLIC int __libc_start_main(int (*main)(int, char **, char **), int argc, char **ubp_av, void (*init)(void), void (*fini)(void), void (*rtld_fini)(void), void *stack_end)
{
    (void)main;
    (void)argc;
    (void)ubp_av;
    (void)init;
    (void)fini;
    (void)rtld_fini;
    (void)stack_end;
    return 0;
}

// 0 because bionic by default assumes multi-threaded processes
SHIM_PUBLIC char __libc_single_threaded = 0;

// TODO: replace with 3rd party allocator
// artDev said I can just return 1 for now
SHIM_PUBLIC int malloc_trim(size_t pad)
{
    (void)pad;
    return 1;
}

SHIM_PUBLIC unsigned long int __getauxval(unsigned long int type)
{
    return getauxval(type);
}

SHIM_PUBLIC int __sigsetjmp(sigjmp_buf sig_buf, int sig_save)
        __attribute__((returns_twice));

SHIM_PUBLIC int __sigsetjmp(sigjmp_buf sig_buf, int sig_save)
{
    return sigsetjmp(sig_buf, sig_save);
}

SHIM_PUBLIC int __strcoll_l(const char *l, const char *r, locale_t loc)
{
    (void)loc;
    return strcmp(l, r);
}

SHIM_PUBLIC size_t __strftime(char *restrict s, size_t n, const char *restrict f, const struct tm *restrict tm)
{
    return strftime(s, n, f, tm);
}

SHIM_PUBLIC double __strtod(const char *s00, char **se)
{
    return strtod(s00, se);
}

SHIM_PUBLIC size_t __strxfrm_l(char *restrict dest, const char *restrict src, size_t n, locale_t loc)
{
    return strxfrm_l(dest, src, n, loc);
}

SHIM_PUBLIC char *get_current_dir_name(void)
{
    return getcwd(NULL, 0);
}

SHIM_PUBLIC char *canonicalize_file_name(const char *path)
{
    return realpath(path, NULL);
}

SHIM_PUBLIC int *__errno_location(void) {
    return __errno();
}
