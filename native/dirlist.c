/* Directory listing shim for labwc desktop-entry port.
 * ABI (Blood FFI slices are (ptr,len) pairs):
 *   wlood_read_dir_names(path, path_len, out, out_cap)
 *     -> bytes written (names joined by '\n', no trailing
 *        newline), or -1 on error/truncation-risk overflow
 *        is reported as -1 when the buffer would overflow.
 */
#include <dirent.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

long wlood_read_dir_names(const char *path, unsigned long path_len,
                        unsigned char *out, unsigned long cap) {
    char *copy = (char *)malloc(path_len + 1);
    if (!copy) return -1;
    memcpy(copy, path, path_len);
    copy[path_len] = '\0';
    DIR *dir = opendir(copy);
    free(copy);
    if (!dir) return -1;
    unsigned long len = 0;
    struct dirent *ent;
    int first = 1;
    while ((ent = readdir(dir)) != NULL) {
        if (ent->d_name[0] == '.' &&
            (ent->d_name[1] == '\0' ||
             (ent->d_name[1] == '.' && ent->d_name[2] == '\0')))
            continue;
        unsigned long n = strlen(ent->d_name);
        unsigned long need = n + (first ? 0 : 1);
        if (len + need > cap) {
            closedir(dir);
            return -1;
        }
        if (!first) out[len++] = '\n';
        memcpy(out + len, ent->d_name, n);
        len += n;
        first = 0;
    }
    closedir(dir);
    return (long)len;
}
