#ifndef __TIME_BARBUX_LIBC_HEADER_
#define __TIME_BARBUX_LIBC_HEADER_

char *asctime(const struct tm *tm);
clock_t clock(void);
char *asctime(const struct tm *tm);
double difftime(time_t time1, time_t time0);
struct tm *gmtime(const time_t *timep);
struct tm *localtime(const time_t *timep);
time_t mktime(struct tm *tm);
struct tm *getdate (const char *string);
void tzset (void);

#endif
