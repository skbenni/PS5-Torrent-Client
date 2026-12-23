#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "net_utils.h"

/* Fills *resp; resp->body must stay valid after the handler returns (static storage) */
typedef void (*http_handler_fn)(const http_request_t *req, http_response_t *resp);

void http_server_init(void);
/* Serves the panel; only returns (-1) if the port cannot be bound */
int http_server_run(int port);
void http_server_register(const char *path, http_handler_fn fn);
void http_response_send(int client_fd, const http_response_t *resp);

#endif
