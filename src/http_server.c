#include "http_server.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

static struct { const char *path; http_handler_fn fn; } handlers[32];
static int num_handlers = 0;
static int ui_srv_fd = -1;
static int payload_srv_fd = -1;

void http_server_init(void) {
    ui_log("HTTP server initializing\n");
}

void http_server_register(const char *path, http_handler_fn fn) {
    if (num_handlers < 32) {
        handlers[num_handlers].path = path;
        handlers[num_handlers].fn = fn;
        num_handlers++;
    }
}

static http_handler_fn find_handler(const char *path) {
    for (int i = 0; i < num_handlers; i++) {
        if (!strcmp(path, handlers[i].path)) return handlers[i].fn;
    }
    return NULL;
}

static const char *method_str(int m) {
    switch (m) { case 0: return "GET"; case 1: return "POST"; default: return "?"; }
}

void http_response_send(int client_fd, const http_response_t *resp) {
    char header[512];
    int hlen = snprintf(header, sizeof(header),
        "HTTP/1.1 %d OK\r\nContent-Type: %s\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n",
        resp->status, resp->content_type ? resp->content_type : "text/plain", resp->body_len);
    net_send_all(client_fd, header, (size_t)hlen);
    if (resp->body && resp->body_len > 0) net_send_all(client_fd, resp->body, resp->body_len);
}

static http_response_t *handle_echo(const http_request_t *req) {
    static char body[1024];
    int n = snprintf(body, sizeof(body),
        "{\"method\":\"%s\",\"path\":\"%s\",\"query\":\"%s\",\"body_len\":%zu}",
        method_str(req->method), req->path, req->query, req->body_len);
    return &(http_response_t){200, "application/json", body, (size_t)n};
}

static http_response_t *handle_panel(const http_request_t *req) {
    (void)req;
    return &(http_response_t){200, "text/html", html_panel, html_panel_len};
}

void http_server_run(void) {
    // Main event loop: accept on both ports
    fd_set rfds;
    int maxfd = 0;
    payload_srv_fd = net_bind_port(9021);
    ui_srv_fd = net_bind_port(12389);

    http_server_register("/panel", handle_panel);
    http_server_register("/api/echo", handle_echo);

    while (1) {
        FD_ZERO(&rfds);
        if (payload_srv_fd >= 0) FD_SET(payload_srv_fd, &rfds), maxfd = payload_srv_fd > maxfd ? payload_srv_fd : maxfd;
        if (ui_srv_fd >= 0) FD_SET(ui_srv_fd, &rfds), maxfd = ui_srv_fd > maxfd ? ui_srv_fd : maxfd;

        struct timeval tv = { .tv_sec = 1, .tv_usec = 0 };
        int ready = select(maxfd + 1, &rfds, NULL, NULL, &tv);
        if (ready <= 0) continue;

        if (payload_srv_fd >= 0 && FD_ISSET(payload_srv_fd, &rfds)) {
            int c = accept(payload_srv_fd, NULL, NULL);
            if (c >= 0) {
                char buf[8192];
                ssize_t n = read(c, buf, sizeof(buf));
                if (n > 0) {
                    http_response_send(c, &(http_response_t){200, "text/plain", "ok", 2});
                }
                close(c);
            }
        }
        if (ui_srv_fd >= 0 && FD_ISSET(ui_srv_fd, &rfds)) {
            int c = accept(ui_srv_fd, NULL, NULL);
            if (c >= 0) {
                char buf[8192];
                ssize_t n = read(c, buf, sizeof(buf));
                if (n > 0) {
                    buf[n < sizeof(buf) ? n : sizeof(buf)-1] = '\0';
                    // Minimal HTTP request parse: METHOD /path HTTP/1.x
                    http_request_t req = {0};
                    char *method = strtok(buf, " \t\r\n");
                    req.method = method && !strcmp(method, "POST") ? 1 : 0;
                    char *path = strtok(NULL, " \t\r\n");
                    if (path) {
                        char *q = strchr(path, '?');
                        if (q) { *q = '\0'; strncpy(req.query, q + 1, sizeof(req.query)-1); }
                        strncpy(req.path, path, sizeof(req.path)-1);
                    }
                    http_handler_fn fn = find_handler(req.path);
                    http_response_t *resp = fn ? fn(&req) :
                        &(http_response_t){404, "text/plain", "not found", 10};
                    http_response_send(c, resp);
                }
                close(c);
            }
        }
    }
}
