#include <langinfo.h>
#include <locale.h>
#include <stddef.h>
#include <string.h>

#include "bionic.h"

/*
 * glibc encodes nl_item as (category << 16) | index, while Bionic's
 * <langinfo.h> uses flat macros.  The caller is a glibc binary, so use the
 * glibc encoding here and provide the C-locale data locally.
 */
#define GLIBC_NL_ITEM(category, index) (((category) << 16) | (index))
#define GLIBC_CODESET GLIBC_NL_ITEM(LC_CTYPE, 14)

static const char c_time[] =
	"Sun\0" "Mon\0" "Tue\0" "Wed\0" "Thu\0" "Fri\0" "Sat\0"
	"Sunday\0" "Monday\0" "Tuesday\0" "Wednesday\0"
	"Thursday\0" "Friday\0" "Saturday\0"
	"Jan\0" "Feb\0" "Mar\0" "Apr\0" "May\0" "Jun\0"
	"Jul\0" "Aug\0" "Sep\0" "Oct\0" "Nov\0" "Dec\0"
	"January\0"   "February\0" "March\0"    "April\0"
	"May\0"       "June\0"     "July\0"     "August\0"
	"September\0" "October\0"  "November\0" "December\0"
	"AM\0" "PM\0"
	"%a %b %e %T %Y\0"
	"%m/%d/%y\0"
	"%H:%M:%S\0"
	"%I:%M:%S %p\0"
	"\0"
	"\0"
	"%m/%d/%y\0"
	"0123456789\0"
	"%a %b %e %T %Y\0"
	"%H:%M:%S";

static const char c_messages[] = "^[yY]\0" "^[nN]\0" "yes\0" "no";
static const char c_numeric[] = ".\0" "";

SHIM_PUBLIC locale_t __duplocale(locale_t locobj)
{
    return duplocale(locobj);
}

SHIM_PUBLIC void __freelocale(locale_t l)
{
    freelocale(l);
}

SHIM_PUBLIC locale_t __newlocale(int locale_category_mask, const char *locale_name, locale_t locale_base)
{
    return newlocale(locale_category_mask, locale_name, locale_base);
}

SHIM_PUBLIC char *__nl_langinfo_l(nl_item item, locale_t loc)
{
    int cat = (int)((unsigned int)item >> 16);
    int idx = (int)((unsigned int)item & 0xffff);
    const char *str;

    (void)loc;

    if (item == GLIBC_CODESET) {
        return (char *)"UTF-8";
    }

    /* glibc _NL_LOCALE_NAME extension. */
    if (idx == 0xffff && cat < LC_ALL) {
        return (char *)"C";
    }

    switch (cat) {
        case LC_NUMERIC:
            if (idx > 1) return (char *)"";
            str = c_numeric;
            break;
        case LC_TIME:
            if (idx > 0x31) return (char *)"";
            str = c_time;
            break;
        case LC_MONETARY:
            if (idx > 0) return (char *)"";
            str = "";
            break;
        case LC_MESSAGES:
            if (idx > 3) return (char *)"";
            str = c_messages;
            break;
        default:
            return (char *)"";
    }

    for (; idx; idx--, str++) {
        for (; *str; str++) {
        }
    }
    return (char *)str;
}

SHIM_PUBLIC char *__nl_langinfo(nl_item locale_item)
{
    return __nl_langinfo_l(locale_item, NULL);
}

SHIM_PUBLIC locale_t __uselocale(locale_t new_locale)
{
    return uselocale(new_locale);
}
