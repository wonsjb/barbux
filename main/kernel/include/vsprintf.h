/* $Id: vsprintf.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


#ifndef __VSPRINTF_H__
#define __VSPRINTF_H__

int vsprintf(char *buf, const char *fmt, va_list args);
int sprintf(char *buffer, const char *fmt, ...);
int snprintf(char *buffer,int taille, const char *fmt, ...);

#endif

