#ifndef NET_UTILS_H
#define NET_UTILS_H

#include <sys/socket.h>

/* Tiny HTTP request representation */
typedef struct {
    int method; /* 0=GET,1=POST,2=PUT,3=DELETE */
    char path[2048];
    char query[8192];
    char body[4096];
    size_t body_len;
} http_request_t;

typedef struct {
    int status;
    const char *content_type;
    const char *body;
    size_t body_len;
} http_response_t;

int http_get_param(const char *haystack, const char *key, char *out, size_t outsz);

int net_bind_port(int port);
int net_send_all(int fd, const void *buf, size_t len);

#endif
