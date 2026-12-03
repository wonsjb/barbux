#include "bstdarg.h"
#include <string.h>
#include <bcurses.h>

#include "bed.h"

extern void __Exit(void);
int vsprintf(char *buf, const char *fmt, va_list args);

void bed_panic(const char *func,const char *fmt,...)
{
	va_list arg;
	char buf[1024];
	endwin();
	memset(buf,0,sizeof(buf));
	va_start(arg,fmt);
	vsprintf(buf,fmt,arg);
	va_end(arg);
	printf("Bed panic in %s\n%s\n",func,buf);
	bed_free_all();
	__Exit();
}
