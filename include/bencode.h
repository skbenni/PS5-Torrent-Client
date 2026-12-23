#ifndef BENCODE_H
#define BENCODE_H

#include <stddef.h>

typedef struct {
    const char *data;
    size_t len;
    size_t pos;
} bencode_ctx_t;

int bencode_dict_get(const bencode_ctx_t *ctx, const char *key, char **out_val, size_t *out_len);

#endif
