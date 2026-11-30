#include "net_utils.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

int http_get_param(const char *haystack, const char *key, char *out, size_t outsz) {
    if (!haystack || !key || !out || outsz == 0) return 0;
    size_t klen = strlen(key);
    const char *p = haystack;
    while (*p) {
        while (*p == '&') p++;
        if (!*p) break;
        if (strncmp(p, key, klen) == 0 && p[klen] == '=') {
            p += klen + 1;
            size_t i = 0;
            while (*p && *p != '&' && i + 1 < outsz) {
                char c = *p++;
                if (c == '+') c = ' ';
                else if (c == '%') {
                    char hex[3] = {0};
                    hex[0] = *p++;
                    hex[1] = *p++;
                    c = (char)strtol(hex, NULL, 16);
                }
                out[i++] = c;
            }
            out[i] = '\0';
            return i > 0;
        }
        while (*p && *p != '&') p++;
    }
    return 0;
}

int net_bind_port(int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        return -1;
    }
    listen(fd, 16);
    return fd;
}

int net_send_all(int fd, const void *buf, size_t len) {
    const char *p = (const char *)buf;
    while (len > 0) {
        ssize_t n = send(fd, p, len, 0);
        if (n <= 0) return -1;
        p += n;
        len -= (size_t)n;
    }
    return 0;
}
