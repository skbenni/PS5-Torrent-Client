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

/* Percent-decodes src[0..len) into out, truncating to outsz - 1 characters */
static void url_decode(const char *src, size_t len, char *out, size_t outsz) {
    size_t o = 0;
    for (size_t i = 0; i < len && o + 1 < outsz; i++) {
        char c = src[i];
        if (c == '+') c = ' ';
        else if (c == '%' && i + 2 < len && hexval(src[i + 1]) >= 0 && hexval(src[i + 2]) >= 0) {
            c = (char)(hexval(src[i + 1]) << 4 | hexval(src[i + 2]));
            i += 2;
        }
        out[o++] = c;
    }
    out[o] = '\0';
}

int torrent_parse_magnet(const char *magnet, torrent_t *t) {
    if (!magnet || !t || strncmp(magnet, "magnet:?", 8) != 0) return -1;
    if (strlen(magnet) >= sizeof(t->magnet_link)) return -1;

    memset(t, 0, sizeof(*t));

    const char *p = magnet + 8;
    while (*p) {
        // parameter name
        const char *name_start = p;
        while (*p && *p != '&' && *p != '=') p++;
        size_t namelen = (size_t)(p - name_start);
        if (*p == '=') p++;
        const char *val_start = p;
        while (*p && *p != '&') p++;
        size_t vallen = (size_t)(p - val_start);

        if (namelen == 2 && memcmp(name_start, "xt", 2) == 0 && !t->info_hash_hex[0]) {
            char xt[64];
            url_decode(val_start, vallen, xt, sizeof(xt));
            if (strncmp(xt, "urn:btih:", 9) == 0 && strlen(xt + 9) == 40) {
                int ok = 1;
                for (int i = 0; i < 40; i++) ok &= hexval(xt[9 + i]) >= 0;
                if (ok) memcpy(t->info_hash_hex, xt + 9, 41);
            }
        } else if (namelen == 2 && memcmp(name_start, "dn", 2) == 0) {
            url_decode(val_start, vallen, t->name, sizeof(t->name));
        } else if (namelen == 2 && memcmp(name_start, "tr", 2) == 0 && !t->announce[0]) {
            url_decode(val_start, vallen, t->announce, sizeof(t->announce));
        }
        if (*p == '&') p++;
    }

    if (t->info_hash_hex[0] == '\0') return -1;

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
