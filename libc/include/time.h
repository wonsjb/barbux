#ifndef __TIME_BARBUX_LIBC_HEADER_
#define __TIME_BARBUX_LIBC_HEADER_

#include <bits/types.h>
#include <asm/types.h>

struct tm
{
  int tm_sec;           /* Seconds. [0-60] (1 leap second) */
  int tm_min;           /* Minutes. [0-59] */
  int tm_hour;          /* Hours.   [0-23] */
  int tm_mday;          /* Day.     [1-31] */
  int tm_mon;           /* Month.   [0-11] */
  int tm_year;          /* Year - 1900.  */
  int tm_wday;          /* Day of week. [0-6] */
  int tm_yday;          /* Days in year.[0-365] */
  int tm_isdst;         /* DST.     [-1/0/1]*/
  long int tm_gmtoff;       /* Seconds east of UTC.  */
  const char *tm_zone;    /* Timezone abbreviation.  */
};

typedef __clock_t clock_t;
typedef time_t suseconds_t;

struct timeval
{
    time_t      tv_sec;     /* seconds */
    suseconds_t tv_usec;    /* microseconds */
};

struct timezone
{
    int tz_minuteswest;     /* minutes west of Greenwich */
    int tz_dsttime;         /* type of DST correction */
};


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
