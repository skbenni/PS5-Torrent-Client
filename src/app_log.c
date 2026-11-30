#include "app_log.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

void app_log_write(const char *level, const char *msg) {
    char buf[128];
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm);
    printf("[%s] [%s] %s\n", buf, level, msg);
}
