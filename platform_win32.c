#define PATH_SEPERATOR '\\'
#define FASH_PATH_MAX  4096

void dirwalk(const char *path, int depth, int with_hidden, void(*callback)(const char *path))
{
    if (depth == 0)
        return;

    char pathbuf[FASH_PATH_MAX];
    sprintf(pathbuf, "%s%c*", path, PATH_SEPERATOR);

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

        sprintf(pathbuf, "%s%c%s", path, PATH_SEPERATOR, name);

        DWORD attributes = find_data.dwFileAttributes;
        if (attributes & FILE_ATTRIBUTE_ARCHIVE) {
            callback(pathbuf);
        } else if (attributes & FILE_ATTRIBUTE_DIRECTORY) {
            dirwalk(pathbuf, depth - 1, with_hidden, callback);
        }
    } while (FindNextFile(find_handle, &find_data));

    FindClose(find_handle);
}
