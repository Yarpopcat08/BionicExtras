#ifndef LIBUCONTEXT_BITS_X86_64_H
#define LIBUCONTEXT_BITS_X86_64_H

#include <stddef.h>
#include <signal.h>

/*
 * Glibc-compatible x86_64 ucontext layout.  Bionic's ucontext_t cannot be
 * used here: its sigset_t is only 8 bytes, while the glibc ABI (and therefore
 * the caller) expects a 128-byte signal mask before __fpregs_mem.
 *
 * The union keeps the glibc 128-byte mask footprint while still giving
 * libucontext_posix.c a sigset_t-compatible member for sigprocmask().
 */

typedef long long libucontext_greg_t;
typedef libucontext_greg_t libucontext_gregset_t[23];

typedef struct libucontext_fpstate {
    unsigned short cwd, swd, ftw, fop;
    unsigned long long rip, rdp;
    unsigned mxcsr, mxcr_mask;
    struct {
        unsigned short significand[4];
        unsigned short exponent;
        unsigned short padding[3];
    } _st[8];
    struct {
        unsigned element[4];
    } _xmm[16];
    unsigned padding[24];
} *libucontext_fpregset_t;

typedef struct {
    libucontext_gregset_t gregs;
    libucontext_fpregset_t fpregs;
    unsigned long long __reserved1[8];
} libucontext_mcontext_t;

typedef struct {
    void *ss_sp;
    int ss_flags;
    size_t ss_size;
} libucontext_stack_t;

typedef struct libucontext_ucontext {
    unsigned long uc_flags;
    struct libucontext_ucontext *uc_link;
    libucontext_stack_t uc_stack;
    libucontext_mcontext_t uc_mcontext;
    union {
        unsigned long __sigmask[128 / sizeof(unsigned long)];
        sigset_t uc_sigmask;
    };
    unsigned long __fpregs_mem[64];
} libucontext_ucontext_t;

#endif // LIBUCONTEXT_BITS_X86_64_H
