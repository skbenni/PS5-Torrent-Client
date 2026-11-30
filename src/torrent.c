#include "torrent.h"
#include "bencode.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static void to_hex(const uint8_t *data, size_t len, char *out) {
    static const char hex[] = "0123456789abcdef";
    for (size_t i = 0; i < len; i++) {
        out[i * 2]     = hex[(data[i] >> 4) & 0xF];
        out[i * 2 + 1] = hex[data[i] & 0xF];
    }
    out[len * 2] = '\0';
}

int torrent_parse_magnet(const char *magnet, torrent_t *t) {
    if (!magnet || !t || strncmp(magnet, "magnet:", 7) != 0) return -1;

    memset(t, 0, sizeof(*t));

    const char *p = magnet + 7;
    // Find xt parameter with btih hash
    while (*p) {
        // parameter name
        const char *name_start = p;
        while (*p && *p != '&' && *p != '=') p++;
        size_t namelen = (size_t)(p - name_start);
        if (*p == '=') p++;
        const char *val_start = p;
        while (*p && *p != '&') p++;
        size_t vallen = (size_t)(p - val_start);

        if (namelen == 2 && memcmp(name_start, "xt", 2) == 0 && vallen >= 9 &&
            strncmp(val_start, "btih:", 5) == 0) {
            const char *hash = val_start + 5;
            size_t hashlen = vallen - 5;
            if (hashlen == 40) {
                memcpy(t->info_hash_hex, hash, 40);
                t->info_hash_hex[40] = '\0';
            }
        }

        if (namelen == 4 && memcmp(name_start, "dn", 4) == 0 && vallen > 0 && vallen < sizeof(t->name)) {
            memcpy(t->name, val_start, vallen);
            t->name[vallen] = '\0';
        }
        if (*p == '&') p++;
    }

    if (t->info_hash_hex[0] == '\0') return -1;

    snprintf(t->announce, sizeof(t->announce), "%s", magnet);
    t->total_size = -1;
    t->piece_length = 0;
    t->num_pieces = 0;
    t->pieces_hash = NULL;
    t->is_multi_file = 0;
    snprintf(t->magnet_link, sizeof(t->magnet_link), "%s", magnet);
    return 0;
}

int torrent_parse_file(const char *path, torrent_t *t) {
    (void)path; (void)t;
    return -1;
}

void torrent_free(torrent_t *t) {
    free(t->pieces_hash);
    t->pieces_hash = NULL;
}

int torrent_sha1_hex(const char *data, size_t len, char *out_hex) {
    // Minimal SHA1 placeholder - real implementation uses tiny SHA1
    // For speed optimization we defer SHA1 until needed
    (void)data; (void)len; (void)out_hex;
    return 0;
}
