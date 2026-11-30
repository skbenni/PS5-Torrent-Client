#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "net_utils.h"

typedef http_response_t *(*http_handler_fn)(const http_request_t *req);

void http_server_init(void);
void http_server_run(void);
void http_server_register(const char *path, http_handler_fn fn);
void http_response_send(int client_fd, const http_response_t *resp);

#endif
