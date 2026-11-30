#include "ui.h"
#include "app_log.h"
#include <stdio.h>
#include <stdarg.h>

extern int klog_printf(const char *fmt, ...);
extern int klog_puts(const char *s);

static int use_klog = 0;

void ui_init(void) {
    klog_printf("[PS5T] UI initialized\n");
    use_klog = 1;
}

void ui_log(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    char buf[1024];
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    app_log_write("INFO", buf);
    if (use_klog) klog_puts(buf);
}

void ui_error(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    char buf[1024];
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    app_log_write("ERROR", buf);
    if (use_klog) klog_puts(buf);
}

void ui_success(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    char buf[1024];
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    app_log_write("SUCCESS", buf);
    if (use_klog) klog_puts(buf);
}

void ui_notify(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    char buf[1024];
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    app_log_write("INFO", buf);
    if (use_klog) klog_puts(buf);
}
