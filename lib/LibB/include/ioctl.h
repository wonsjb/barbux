#ifndef __BARBUX_IOCTL_LIST
#define __BARBUX_IOCTL_LIST


int ioctl(int,int,void *);

/*** console ***/
#define ECHO		10
#define NOECHO		11
#define BLOCK		12
#define NOBLOCK		13
#define SCROLL		14
#define NOSCROLL	15

#endif
