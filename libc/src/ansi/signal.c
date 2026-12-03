#include <string.h>
#include <stdio.h>

char *strsignal(int sig)
{
    // XXX implement me better
    static char buf[50];
    sprintf(buf, "Signal %d", sig);
    return buf;
}
