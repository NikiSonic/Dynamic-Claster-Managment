//лог

#include <stdio.h>
#include <time.h>

#include "log.h"

void log_time(void)
{
    time_t     now = time(NULL);
    struct tm *t   = localtime(&now);
    printf("[%02d:%02d:%02d] ", t->tm_hour, t->tm_min, t->tm_sec);
}
