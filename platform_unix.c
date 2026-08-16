#define PATH_SEPERATOR '/'
#define FASH_PATH_MAX  4096

FashResult hash_file(const char *path, U8 *output)
{
    int rc = FASH_ERR;

    blake3_hasher hasher;
    blake3_hasher_init(&hasher);

    struct stat s;
    if (stat(path, &s) != 0) {
        perror("stat");
        goto ret;
    }

    size_t fsize = s.st_size;
    if (fsize == 0)
        goto ret;

    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror("open");
        goto ret;
    }

    U8 *content = DECLTYPE_CAST(content) mmap(NULL, fsize, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (content == MAP_FAILED) {
        perror("mmap");
    }

    blake3_hasher_update(&hasher, content, fsize);
    blake3_hasher_finalize(&hasher, output, BLAKE3_OUT_LEN);

    rc = FASH_OK;
    munmap(content, fsize);

ret:
    return rc;
}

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

        snprintf(pathbuf, sizeof(pathbuf), "%s%c%s", path, PATH_SEPERATOR, name);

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
