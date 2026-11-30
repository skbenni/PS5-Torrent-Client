#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "ui.h"
#include "app_log.h"
#include "net_utils.h"
#include "http_server.h"
#include "http_web.h"
#include "storage.h"
#include "torrent.h"

extern int klog_printf(const char *fmt, ...);
extern int klog_puts(const char *s);
extern int sceKernelSendNotificationRequest(int device, void *request, size_t request_size, int flags);
extern int sceAppInstUtilInitialize(void);
extern int sceAppInstUtilTerminate(void);
extern int sceSystemServiceLaunchWebBrowser(const char *uri, void *args);
extern int sceUserServiceInitialize(void *params);
extern int sceUserServiceTerminate(void);
extern int sceSystemServiceLaunchApp(const char *id, const char *args[], void *params);
extern int sceKernelGetUcredAuthid(int uid, uint64_t *authid);
extern int sceKernelGetUcredAuthidOfPid(int pid, uint64_t *authid);

#define TARGET "PS5TorrentOptimized"
#define PORT 9021
#define UI_PORT 12389

static int use_klog = 0;

void ui_init(void) {
    extern int __klog_init(void);
    __klog_init();
    klog_printf("=== %s Initializing ===\n", TARGET);
    use_klog = 1;
}

void ui_log(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    char buf[512];
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    app_log_write("INFO", buf);
    klog_puts(buf);
}

void ui_error(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    char buf[512];
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    klog_puts(buf);
}

void ui_success(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    char buf[512];
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    klog_puts(buf);
}

void ui_notify(const char *fmt, ...) {
    (void)fmt;
}

int main(void) {
    ui_init();
    klog_puts("[PS5T] Starting PS5Torrent Optimized v0.1.0\n");

    // Initialize user service
    sceUserServiceInitialize(NULL);

    // Initialize app instance util
    sceAppInstUtilInitialize();

    // Initialize UI
    ui_init();
    klog_puts("[PS5T] UI ready\n");

    // Start HTTP server for UI panel
    http_server_init();

    // Start listening on port 9021 (payload) and UI on 12389 (panel)
    // The payload listens on 9021; UI panel HTTP server runs on 12389
    if (!net_bind_port(PORT)) {
        klog_puts("[PS5T] Failed to bind payload port\n");
        return 1;
    }
    if (!net_bind_port(UI_PORT)) {
        klog_puts("[PS5T] Failed to bind UI port\n");
        return 1;
    }

    klog_puts("[PS5T] PS5Torrent Optimized listening on 9021 (payload) and 12389 (UI)\n");
    fflush(stdout);

    // Run HTTP servers forever
    http_server_run();

    // Shutdown (never reached in practice)
    sceAppInstUtilTerminate();
    sceUserServiceTerminate();

    return 0;
}
