#define PATH_SEPERATOR '/'
#define FASH_PATH_MAX  4096

void dirwalk(const char *path, int depth, int with_hidden, void(*callback)(const char *path))
{
    if (depth == 0)
        return;

    struct dirent *dirent;
    char pathbuf[FASH_PATH_MAX];
    DIR *dir = opendir(path);
    if (!dir)
        return;

    while ((dirent = readdir(dir))) {
        const char *name = dirent->d_name;
        if (!with_hidden && *name == '.') {
            continue;
        } else {
            if (!strcmp(name, ".") || !strcmp(name, ".."))
                continue;
        }

        sprintf(pathbuf, "%s%c%s", path, PATH_SEPERATOR, name);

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
