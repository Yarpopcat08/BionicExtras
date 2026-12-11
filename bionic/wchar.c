#include <wctype.h>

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
