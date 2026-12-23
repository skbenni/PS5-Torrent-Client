#include "net_utils.h"
#include <netinet/in.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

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
                    int hi = hexval(p[0]);
                    int lo = hi < 0 ? -1 : hexval(p[1]);
                    if (lo < 0 || (hi | lo) == 0) return 0; /* malformed or %00 */
                    c = (char)(hi << 4 | lo);
                    p += 2;
                }
                out[i++] = c;
            }
            out[i] = '\0';
            if (*p && *p != '&') return 0; /* does not fit */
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
    if (listen(fd, 16) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

int net_send_all(int fd, const void *buf, size_t len) {
    const char *p = (const char *)buf;
    while (len > 0) {
        ssize_t n = send(fd, p, len, MSG_NOSIGNAL);
        if (n <= 0) return -1;
        p += n;
        len -= (size_t)n;
    }
    return 0;
}
