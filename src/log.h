//LOG = printf, но сначала печатает [чч:мм:сс]

#ifndef LOG_H
#define LOG_H

#include <stdio.h>

void log_time(void);

#define LOG(...)  do { log_time(); printf(__VA_ARGS__); } while (0)

#endif
