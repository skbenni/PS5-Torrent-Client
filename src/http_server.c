#include "http_server.h"
#include "http_web.h"
#include "storage.h"
#include "torrent.h"
#include "ui.h"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#define MAX_CLIENTS 16
#define CLIENT_TIMEOUT_SEC 10

static struct { const char *path; http_handler_fn fn; } handlers[32];
static int num_handlers = 0;

/* Connections whose request header has not arrived completely yet */
static struct {
    int fd;
    size_t len;
    time_t deadline;
    char buf[16384];
} clients[MAX_CLIENTS];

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

static const char *reason_str(int status) {
    switch (status) {
        case 200: return "OK";
        case 400: return "Bad Request";
        case 404: return "Not Found";
        case 414: return "URI Too Long";
        case 501: return "Not Implemented";
        default:  return "Error";
    }
}

static void set_text(http_response_t *resp, int status, const char *text) {
    *resp = (http_response_t){status, "text/plain; charset=utf-8", text, strlen(text)};
}

void http_response_send(int client_fd, const http_response_t *resp) {
    char header[512];
    int hlen = snprintf(header, sizeof(header),
        "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n",
        resp->status, reason_str(resp->status),
        resp->content_type ? resp->content_type : "text/plain", resp->body_len);
    if (net_send_all(client_fd, header, (size_t)hlen) < 0) return;
    if (resp->body && resp->body_len > 0) net_send_all(client_fd, resp->body, resp->body_len);
}

/* Copies src as JSON string content; stops before the buffer is full */
static void json_escape(const char *src, char *out, size_t outsz) {
    size_t o = 0;
    for (; *src && o + 7 < outsz; src++) {
        unsigned char c = (unsigned char)*src;
        if (c == '"' || c == '\\') { out[o++] = '\\'; out[o++] = (char)c; }
        else if (c < 0x20) o += (size_t)snprintf(out + o, outsz - o, "\\u%04x", c);
        else out[o++] = (char)c;
    }
    out[o] = '\0';
}

static void handle_echo(const http_request_t *req, http_response_t *resp) {
    static char path[4096], query[16384], body[sizeof(path) + sizeof(query) + 128];
    json_escape(req->path, path, sizeof(path));
    json_escape(req->query, query, sizeof(query));
    int n = snprintf(body, sizeof(body),
        "{\"method\":\"%s\",\"path\":\"%s\",\"query\":\"%s\",\"body_len\":%zu}",
        method_str(req->method), path, query, req->body_len);
    *resp = (http_response_t){200, "application/json", body, (size_t)n};
}

static void handle_panel(const http_request_t *req, http_response_t *resp) {
    (void)req;
    *resp = (http_response_t){200, "text/html", html_panel, html_panel_len};
}

static void handle_start(const http_request_t *req, http_response_t *resp) {
    static char magnet[sizeof(req->query)];
    static torrent_t torrent;
    static char body[256];
    if (!http_get_param(req->query, "magnet", magnet, sizeof(magnet)) ||
        torrent_parse_magnet(magnet, &torrent) != 0) {
        set_text(resp, 400, "magnet no valido");
        return;
    }
    // There is no download engine yet: do not report success
    snprintf(body, sizeof(body), "magnet valido (%s), pero la descarga aun no esta implementada",
        torrent.info_hash_hex);
    set_text(resp, 501, body);
}

static void handle_path(const http_request_t *req, http_response_t *resp) {
    char path[sizeof(g_download_root)];
    if (!http_get_param(req->query, "path", path, sizeof(path)) || storage_pick_root(path) != 0) {
        set_text(resp, 400, "ruta no valida (debe ser absoluta y sin ..)");
        return;
    }
    set_text(resp, 200, g_download_root);
}

static void handle_request(int fd, char *buf) {
    static http_request_t req;
    http_response_t resp;
    memset(&req, 0, sizeof(req));

    // Minimal HTTP request parse: METHOD /path HTTP/1.x
    buf[strcspn(buf, "\r\n")] = '\0';
    char *method = strtok(buf, " \t");
    char *path = method ? strtok(NULL, " \t") : NULL;
    if (!path) {
        set_text(&resp, 400, "bad request");
        http_response_send(fd, &resp);
        return;
    }
    req.method = !strcmp(method, "POST") ? 1 : 0;
    char *q = strchr(path, '?');
    if (q) *q++ = '\0';
    else q = "";
    if (strlen(path) >= sizeof(req.path) || strlen(q) >= sizeof(req.query)) {
        set_text(&resp, 414, "request too long");
        http_response_send(fd, &resp);
        return;
    }
    strcpy(req.path, path);
    strcpy(req.query, q);

    http_handler_fn fn = find_handler(req.path);
    if (fn) fn(&req, &resp);
    else set_text(&resp, 404, "not found");
    http_response_send(fd, &resp);
}

static void client_close(int i) {
    close(clients[i].fd);
    clients[i].fd = -1;
}

static void client_accept(int srv_fd) {
    int c = accept(srv_fd, NULL, NULL);
    if (c < 0) return;
    fcntl(c, F_SETFL, 0); // FreeBSD: accepted sockets inherit O_NONBLOCK
    int slot = 0;
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].fd < 0) { slot = i; break; }
        if (clients[i].deadline < clients[slot].deadline) slot = i;
    }
    if (clients[slot].fd >= 0) client_close(slot); // table full: drop the oldest
    if (c >= FD_SETSIZE) { close(c); return; }
    struct timeval tv = { .tv_sec = 5, .tv_usec = 0 };
    setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    clients[slot].fd = c;
    clients[slot].len = 0;
    clients[slot].deadline = time(NULL) + CLIENT_TIMEOUT_SEC;
}

static void client_read(int i) {
    size_t room = sizeof(clients[i].buf) - 1 - clients[i].len;
    ssize_t n = read(clients[i].fd, clients[i].buf + clients[i].len, room);
    if (n <= 0) { client_close(i); return; }
    clients[i].len += (size_t)n;
    clients[i].buf[clients[i].len] = '\0';
    if (strstr(clients[i].buf, "\r\n\r\n")) {
        handle_request(clients[i].fd, clients[i].buf);
        client_close(i);
    } else if (clients[i].len == sizeof(clients[i].buf) - 1) {
        http_response_t resp;
        set_text(&resp, 414, "request too long");
        http_response_send(clients[i].fd, &resp);
        client_close(i);
    }
}

int http_server_run(int port) {
    int srv_fd = net_bind_port(port);
    if (srv_fd < 0) return -1;
    // The connection may be gone again between select() and accept()
    fcntl(srv_fd, F_SETFL, O_NONBLOCK);

    for (int i = 0; i < MAX_CLIENTS; i++) clients[i].fd = -1;

    http_server_register("/panel", handle_panel);
    http_server_register("/api/echo", handle_echo);
    http_server_register("/api/start", handle_start);
    http_server_register("/api/path", handle_path);

    ui_log("Panel listening on port %d\n", port);
    fflush(stdout);

    while (1) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(srv_fd, &rfds);
        int maxfd = srv_fd;
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i].fd < 0) continue;
            FD_SET(clients[i].fd, &rfds);
            if (clients[i].fd > maxfd) maxfd = clients[i].fd;
        }

        struct timeval tv = { .tv_sec = 1, .tv_usec = 0 };
        int ready = select(maxfd + 1, &rfds, NULL, NULL, &tv);
        time_t now = time(NULL);
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i].fd < 0) continue;
            if (ready > 0 && FD_ISSET(clients[i].fd, &rfds)) client_read(i);
            else if (now >= clients[i].deadline) client_close(i);
        }
        if (ready > 0 && FD_ISSET(srv_fd, &rfds)) client_accept(srv_fd);
    }
}
