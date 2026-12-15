#include <wctype.h>
#include <wchar.h>

#include "bionic.h"

SHIM_PUBLIC int __iswctype_l(wint_t c, wctype_t t, locale_t l)
{
    (void)l;
    return iswctype(c, t);
}

SHIM_PUBLIC wctype_t __wctype_l(const char *s, locale_t l)
{
    (void)l;
    return wctype(s);
}

SHIM_PUBLIC wint_t __towupper_l(wint_t c, locale_t l)
{
    (void)l;
    return towupper(c);
}

SHIM_PUBLIC wint_t __towlower_l(wint_t c, locale_t l)
{
    (void)l;
    return towlower(c);
}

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