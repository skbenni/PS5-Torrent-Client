#ifndef STORAGE_H
#define STORAGE_H

#include <sys/types.h>

/* Pick download root among USB / internal / M.2 */
const char *storage_list_roots(char roots[][512], int max);
int storage_pick_root(const char *path);

/* Resolve absolute download directory from UI input */
int storage_resolve_download_path(const char *relative_path, char *out, size_t outsz);

/* Current download root */
extern char g_download_root[1024];

#endif
