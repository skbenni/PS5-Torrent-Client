#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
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

#define UI_PORT 12389

int main(void) {
    int ret = 0;

    // A client closing its connection must not kill the payload
    signal(SIGPIPE, SIG_IGN);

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

    // Port 9021 belongs to the ELF loader, so the payload only serves the panel
    if (http_server_run(UI_PORT) < 0) {
        ui_error("[PS5T] Failed to bind UI port %d (already running?)\n", UI_PORT);
        ret = 1;
    }

    // Shutdown (only reached if the panel could not be started)
    sceAppInstUtilTerminate();
    sceUserServiceTerminate();

    return ret;
}
