#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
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

// TODO: move to wchar.c
SHIM_PUBLIC int __wcscoll_l(const wchar_t *l, const wchar_t *r, locale_t loc)
{
    (void)loc;
    return wcscmp(l, r);
}

SHIM_PUBLIC size_t __wcsftime_l(wchar_t *restrict wcs, size_t n, const wchar_t *restrict f, const struct tm *restrict tm, locale_t loc)
{
    (void)loc;
    return wcsftime(wcs, n, f, tm);
}

SHIM_PUBLIC size_t __wcsxfrm_l(wchar_t *restrict dest, const wchar_t *restrict src, size_t n, locale_t loc)
{
    (void)loc;
    return wcsxfrm(dest, src, n);
}

// was genuinely easier to steal the impl
SHIM_PUBLIC int __isoc23_fscanf(FILE *fp, const char *fmt, ...)
{
    int ret;
    va_list ap;
    va_start(ap, fmt);
    ret = vfscanf(fp, fmt, ap);
    va_end(ap);
    return (ret);
}

SHIM_PUBLIC int __isoc23_sscanf(const char *str, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);

    int ret = vsscanf(str, fmt, ap);

    va_end(ap);
    return ret;
}

SHIM_PUBLIC int __isoc99_sscanf(const char *str, const char *fmt, ...) __attribute__((alias("__isoc23_sscanf")));

int __isoc23_vsscanf(const char * restrict s, const char * restrict format, va_list arg)
{
    return vsscanf(s, format, arg);
}

// C23 strtol/wcstol accept a 0b/0B prefix for base 0 or base 2.  Bionic's
// converters do not, so strip the prefix and convert the magnitude ourselves.
static const char *c23_binary_digits(const char *nptr, int base, int *negative)
{
    if (base != 0 && base != 2)
        return NULL;

    const char *p = nptr;

    while (isspace((unsigned char)*p))
        p++;

    *negative = 0;
    if (*p == '+' || *p == '-') {
        *negative = (*p == '-');
        p++;
    }

    if (p[0] == '0' && (p[1] == 'b' || p[1] == 'B') &&
        (p[2] == '0' || p[2] == '1'))
        return p + 2;

    return NULL;
}

static const wchar_t *c23_binary_digits_w(const wchar_t *nptr, int base, int *negative)
{
    if (base != 0 && base != 2)
        return NULL;

    const wchar_t *p = nptr;

    while (iswspace((wint_t)*p))
        p++;

    *negative = 0;
    if (*p == L'+' || *p == L'-') {
        *negative = (*p == L'-');
        p++;
    }

    if (p[0] == L'0' && (p[1] == L'b' || p[1] == L'B') &&
        (p[2] == L'0' || p[2] == L'1'))
        return p + 2;

    return NULL;
}

// Returns -1 when Bionic should handle the input, 0 on success, and 1 when
// the unsigned magnitude overflowed.
static int c23_parse_unsigned_long(const char *nptr, char **endptr, int base,
                                   unsigned long *magnitude, int *negative,
                                   int *saved_errno)
{
    const char *digits = c23_binary_digits(nptr, base, negative);

    if (digits == NULL)
        return -1;

    *saved_errno = errno;
    errno = 0;

    char *end;
    *magnitude = strtoul(digits, &end, 2);
    int overflow = (errno == ERANGE);

    if (endptr != NULL)
        *endptr = end;

    return overflow;
}

static int c23_parse_unsigned_long_long(const char *nptr, char **endptr, int base,
                                        unsigned long long *magnitude, int *negative,
                                        int *saved_errno)
{
    const char *digits = c23_binary_digits(nptr, base, negative);

    if (digits == NULL)
        return -1;

    *saved_errno = errno;
    errno = 0;

    char *end;
    *magnitude = strtoull(digits, &end, 2);
    int overflow = (errno == ERANGE);

    if (endptr != NULL)
        *endptr = end;

    return overflow;
}

static int c23_parse_unsigned_long_w(const wchar_t *nptr, wchar_t **endptr, int base,
                                     unsigned long *magnitude, int *negative,
                                     int *saved_errno)
{
    const wchar_t *digits = c23_binary_digits_w(nptr, base, negative);

    if (digits == NULL)
        return -1;

    *saved_errno = errno;
    errno = 0;

    wchar_t *end;
    *magnitude = wcstoul(digits, &end, 2);
    int overflow = (errno == ERANGE);

    if (endptr != NULL)
        *endptr = end;

    return overflow;
}

static long finish_signed_long(unsigned long magnitude, int negative, int overflow, int saved_errno)
{
    unsigned long limit = (unsigned long)LONG_MAX + (negative ? 1u : 0u);

    if (overflow || magnitude > limit) {
        errno = ERANGE;
        return negative ? LONG_MIN : LONG_MAX;
    }

    errno = saved_errno;
    if (negative) {
        if (magnitude == (unsigned long)LONG_MAX + 1u)
            return LONG_MIN;
        return -(long)magnitude;
    }
    return (long)magnitude;
}

static long long finish_signed_long_long(unsigned long long magnitude, int negative, int overflow, int saved_errno)
{
    unsigned long long limit = (unsigned long long)LLONG_MAX + (negative ? 1u : 0u);

    if (overflow || magnitude > limit) {
        errno = ERANGE;
        return negative ? LLONG_MIN : LLONG_MAX;
    }

    errno = saved_errno;
    if (negative) {
        if (magnitude == (unsigned long long)LLONG_MAX + 1u)
            return LLONG_MIN;
        return -(long long)magnitude;
    }
    return (long long)magnitude;
}

static unsigned long finish_unsigned_long(unsigned long magnitude, int negative, int overflow, int saved_errno)
{
    if (overflow)
        return ULONG_MAX;

    errno = saved_errno;
    return negative ? 0 - magnitude : magnitude;
}

static unsigned long long finish_unsigned_long_long(unsigned long long magnitude, int negative, int overflow, int saved_errno)
{
    if (overflow)
        return ULLONG_MAX;

    errno = saved_errno;
    return negative ? 0 - magnitude : magnitude;
}

SHIM_PUBLIC long __isoc23_strtol(const char *nptr, char **endptr, int base)
{
    unsigned long magnitude;
    int negative;
    int saved_errno;
    int overflow = c23_parse_unsigned_long(nptr, endptr, base, &magnitude, &negative, &saved_errno);

    if (overflow < 0)
        return strtol(nptr, endptr, base);

    return finish_signed_long(magnitude, negative, overflow, saved_errno);
}

SHIM_PUBLIC unsigned long __isoc23_strtoul(const char *nptr, char **endptr, int base)
{
    unsigned long magnitude;
    int negative;
    int saved_errno;
    int overflow = c23_parse_unsigned_long(nptr, endptr, base, &magnitude, &negative, &saved_errno);

    if (overflow < 0)
        return strtoul(nptr, endptr, base);

    return finish_unsigned_long(magnitude, negative, overflow, saved_errno);
}

SHIM_PUBLIC long long __isoc23_strtoll(const char *nptr, char **endptr, int base)
{
    unsigned long long magnitude;
    int negative;
    int saved_errno;
    int overflow = c23_parse_unsigned_long_long(nptr, endptr, base, &magnitude, &negative, &saved_errno);

    if (overflow < 0)
        return strtoll(nptr, endptr, base);

    return finish_signed_long_long(magnitude, negative, overflow, saved_errno);
}

SHIM_PUBLIC unsigned long long __isoc23_strtoull(const char *nptr, char **endptr, int base)
{
    unsigned long long magnitude;
    int negative;
    int saved_errno;
    int overflow = c23_parse_unsigned_long_long(nptr, endptr, base, &magnitude, &negative, &saved_errno);

    if (overflow < 0)
        return strtoull(nptr, endptr, base);

    return finish_unsigned_long_long(magnitude, negative, overflow, saved_errno);
}

SHIM_PUBLIC long __isoc23_wcstol(const wchar_t *nptr, wchar_t **endptr, int base)
{
    unsigned long magnitude;
    int negative;
    int saved_errno;
    int overflow = c23_parse_unsigned_long_w(nptr, endptr, base, &magnitude, &negative, &saved_errno);

    if (overflow < 0)
        return wcstol(nptr, endptr, base);

    return finish_signed_long(magnitude, negative, overflow, saved_errno);
}

SHIM_PUBLIC int *__errno_location(void) {
    return __errno();
}
