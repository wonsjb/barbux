#ifndef __SETJMP_BARBUX_LIBC_HEADER_
#define __SETJMP_BARBUX_LIBC_HEADER_

void longjmp(jmp_buf env, int val);
int setjmp(jmp_buf env);

#endif
