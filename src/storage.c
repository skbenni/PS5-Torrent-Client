#include "storage.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

char g_download_root[1024] = "/user/home/PS5Torrent";

const char *storage_list_roots(char roots[][512], int max) {
    int i = 0;
    if (i < max) snprintf(roots[i++], 512, "/user/home");
    if (i < max) snprintf(roots[i++], 512, "/user/external");   /* USB */
    if (i < max) snprintf(roots[i++], 512, "/user/m2");           /* M.2 NVMe */
    if (i < max) snprintf(roots[i++], 512, "/system_data");        /* Internal */
    return roots[0];
}

int storage_pick_root(const char *path) {
    if (!path || path[0] != '/') return -1;
    for (const char *p = path; (p = strstr(p, "/..")) != NULL; p += 3) {
        if (p[3] == '/' || p[3] == '\0') return -1;
    }
    size_t l = strlen(path);
    if (l >= sizeof(g_download_root)) return -1;
    memcpy(g_download_root, path, l + 1);
    return 0;
}

int storage_resolve_download_path(const char *relative_path, char *out, size_t outsz) {
    if (!relative_path || !relative_path[0]) relative_path = g_download_root;
    if (relative_path[0] == '/') {
        if (strlen(relative_path) + 1 > outsz) return -1;
        memcpy(out, relative_path, strlen(relative_path) + 1);
    } else {
        int n = snprintf(out, outsz, "%s/%s", g_download_root, relative_path);
        if (n < 0 || (size_t)n >= outsz) return -1;
    }
    return 0;
}
