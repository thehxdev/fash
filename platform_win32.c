#define PATH_SEPERATOR '\\'
#define FASH_PATH_MAX  4096

FashResult hash_file(const char *path, U8 *output)
{
    size_t nread;
    int rc = FASH_ERR;

    blake3_hasher hasher;
    blake3_hasher_init(&hasher);

    FILE *fp = fopen(path, "rb");
    if (!fp) {
        perror("fopen");
        goto ret;
    }

    static const size_t read_size = MB(1);
    U8 *buffer = malloc(read_size);
    ASSERT(buffer);

    while ((nread = fread(buffer, sizeof(*buffer), read_size, fp)) > 0) {
        blake3_hasher_update(&hasher, buffer, nread);
    }
    blake3_hasher_finalize(&hasher, output, BLAKE3_OUT_LEN);

    fclose(fp);
    free(buffer);
    rc = FASH_OK;
ret:
    return rc;
}

void dirwalk(const char *path, int depth, int with_hidden, void(*callback)(const char *path))
{
    if (depth == 0)
        return;

    char pathbuf[FASH_PATH_MAX];
    snprintf(pathbuf, sizeof(pathbuf), "%s%c*", path, PATH_SEPERATOR);

    WIN32_FIND_DATA find_data;
    HANDLE find_handle = FindFirstFile(pathbuf, &find_data);
    if (find_handle == INVALID_HANDLE_VALUE) {
        puts("invalid handle");
        return;
    }

    do {
        const char *name = find_data.cFileName;
        if (!with_hidden && *name == '.') {
            continue;
        } else {
            if (!strcmp(name, ".") || !strcmp(name, ".."))
                continue;
        }

        snprintf(pathbuf, sizeof(pathbuf), "%s%c%s", path, PATH_SEPERATOR, name);

        DWORD attributes = find_data.dwFileAttributes;
        if (attributes & FILE_ATTRIBUTE_ARCHIVE) {
            callback(pathbuf);
        } else if (attributes & FILE_ATTRIBUTE_DIRECTORY) {
            dirwalk(pathbuf, depth - 1, with_hidden, callback);
        }
    } while (FindNextFile(find_handle, &find_data));

    FindClose(find_handle);
}
