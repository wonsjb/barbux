#ifndef _BITS_SIGSET_BARBUX_LIBC_HEADER_
#define _BITS_SIGSET_BARBUX_LIBC_HEADER_
typedef int __sig_atomic_t;

/* A `sigset_t' has a bit for each signal.  */

# define _SIGSET_NWORDS (1024 / (8 * sizeof (unsigned long int)))

typedef struct
{
    unsigned long int __val[_SIGSET_NWORDS];
} __sigset_t;

#endif

