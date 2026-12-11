#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <wctype.h>

#include "bionic.h"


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
