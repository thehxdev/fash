#include <stddef.h>
#include <string.h>
#include <dirent.h>
#include <stdbool.h>

#include "core.h"
#include "dirwalk.h"

void path_parent_name_join(char *restrict buf, const char *restrict parent, const char *restrict name) {
    while (*parent != 0)
        *buf++ = *parent++;
    *buf++ = '/';
    while (*name != 0)
        *buf++ = *name++;
    *buf = 0;
}

void dirwalk(const char *path, int depth, int with_hidden, dirwalk_callback_t callback) {
    if (depth == 0)
        return;

    struct dirent *dirent;
    char pathbuf[FASH_PATH_MAX];
    DIR *dir = opendir(path);
    if (dir == NULL)
        return;

    while ((dirent = readdir(dir))) {
        const char *name = dirent->d_name;
        if (!with_hidden) {
            // If we gonna ignore all hidden files (more likely condition) then
            // ignore all names that start with '.' character. It's faster than
            // calling `strcmp` twice for each directory entry.
            if (*name == '.')
                continue;
        } else {
            // But if we include hidden files, ignore "." and ".." to avoid
            // infinite recursion.
            if (!strcmp(name, ".") || !strcmp(name, ".."))
                continue;
        }

        path_parent_name_join(pathbuf, path, name);
        switch (dirent->d_type) {
            case DT_REG:
                callback(pathbuf);
                break;

            case DT_DIR:
                dirwalk(pathbuf, depth - 1, with_hidden, callback);
                break;
        }
    }

    closedir(dir);
}
