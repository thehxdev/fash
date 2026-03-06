#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <stdbool.h>

#include "core.h"
#include "dirwalk.h"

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
        if (!strcmp(name, ".") || !strcmp(name, ".."))
            continue;

        if (!with_hidden && *name == '.')
            continue;

        switch (dirent->d_type) {
            case DT_DIR:
                {
                    snprintf(pathbuf, sizeof(pathbuf) - 1, "%s/%s", path, name);
                    dirwalk(pathbuf, depth - 1, with_hidden, callback);
                }
                break;

            case DT_REG:
                callback(path, name);
                break;
        }
    }

    closedir(dir);
}
