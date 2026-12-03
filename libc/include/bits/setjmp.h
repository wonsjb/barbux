#ifndef __BITS_SETJMP_BARBUX_LIBC_HEADER_
#define __BITS_SETJMP_BARBUX_LIBC_HEADER_

#define JB_BX  0
#define JB_SI  1
#define JB_DI  2
#define JB_BP  3
#define JB_SP  4
#define JB_PC  5
#define JB_SIZE 24

typedef int __jmp_buf[6];

/* Test if longjmp to JMPBUF would unwind the frame
 *    containing a local variable at ADDRESS.  */
#define _JMPBUF_UNWINDS(jmpbuf, address) \
      ((void *) (address) < (void *) (jmpbuf)[JB_SP])


#endif

