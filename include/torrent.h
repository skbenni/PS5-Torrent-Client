#ifndef TORRENT_H
#define TORRENT_H

#include <stdint.h>
#include <stddef.h>

/* Torrent metadata parsed from .torrent or magnet */
typedef struct {
    char info_hash_hex[41];
    char name[512];
    char announce[1024];
    int64_t total_size;
    size_t piece_length;
    size_t num_pieces;
    uint8_t *pieces_hash; /* num_pieces * 20 */
    int is_multi_file;
    /* Only used when magnet metadata not yet fetched */
    char magnet_link[2048];
} torrent_t;

int torrent_parse_magnet(const char *magnet, torrent_t *t);
int torrent_parse_file(const char *path, torrent_t *t);
void torrent_free(torrent_t *t);
int torrent_sha1_hex(const char *data, size_t len, char *out_hex);

#endif
