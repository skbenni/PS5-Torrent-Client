#ifndef UI_H
#define UI_H

#include <stdarg.h>

void ui_init(void);
void ui_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void ui_error(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void ui_success(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void ui_notify(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#endif
