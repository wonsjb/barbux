#ifndef __PANIC_BARBUX_HEADER_FILE
#define __PANIC_BARBUX_HEADER_FILE

void panic(const char * fmt, ...);
void kernel_panic();

#ifdef DIAGNOSTIC

void assert(const char *, int,  const char *, const char *);
#define ASSERT(x)	if(!(x)) assert(__FILE__, __LINE__, __func__, #x)

#else

#define ASSERT(x)

#endif	/* DIAGNOSTIC */


#endif /* __PANIC_BARBUX_HEADER_FILE */
