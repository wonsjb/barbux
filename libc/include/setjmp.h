#ifndef __SETJMP_BARBUX_LIBC_HEADER_
#define __SETJMP_BARBUX_LIBC_HEADER_

#include <bits/setjmp.h>        /* Get `__jmp_buf'.  */
#include <bits/sigset.h>        /* Get `__sigset_t'.  */


/* Calling environment, plus possibly a saved signal mask.  */
typedef struct __jmp_buf_tag    /* C++ doesn't like tagless structs.  */
{
    /* NOTE: The machine-dependent definitions of `__sigsetjmp'
       assume that a `jmp_buf' begins with a `__jmp_buf' and that
       `__mask_was_saved' follows it.  Do not move these members
       or add others before it.  */
    __jmp_buf __jmpbuf;     /* Calling environment.  */
    int __mask_was_saved;   /* Saved the signal mask?  */
    __sigset_t __saved_mask;    /* Saved signal mask.  */
} jmp_buf[1];


void longjmp(jmp_buf env, int val);
int setjmp(jmp_buf env);

#endif
