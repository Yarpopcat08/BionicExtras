#ifndef LIBUCONTEXT_LIBUCONTEXT_H
#define LIBUCONTEXT_LIBUCONTEXT_H

#include <stddef.h>

#include "../main_header.h"

#if defined(__x86_64__)
#include "arch/x86_64/bits_x86_64.h"
#elif defined(__i386__)
#include "arch/x86/bits_x86.h"
#else
#include <ucontext.h>
typedef ucontext_t libucontext_ucontext_t;
#endif

#ifdef __cplusplus
extern "C" {
#endif

#if defined(__clang__)
/*
 * On x86/x86_64 libucontext_ucontext_t deliberately uses the glibc layout,
 * not Bionic's ucontext_t, so the compiler's builtin declarations do not
 * match.  The ABI is intentional, not an accidental redeclaration.
 */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wincompatible-library-redeclaration"
#endif

SHIM_PUBLIC int  libucontext_getcontext(libucontext_ucontext_t *);
SHIM_PUBLIC void libucontext_makecontext(libucontext_ucontext_t *, void (*)(void), int, ...);
SHIM_PUBLIC int  libucontext_setcontext(const libucontext_ucontext_t *);
SHIM_PUBLIC int  libucontext_swapcontext(libucontext_ucontext_t *, const libucontext_ucontext_t *);

#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#ifdef __cplusplus
} // extern "C"
#endif

#endif // LIBUCONTEXT_LIBUCONTEXT_H
