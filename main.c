typedef enum {
    FASH_OK,
    FASH_ERR,
} FashResult;

static char *seperator = " :: ";
static int depth = 1, with_hidden = false;

static FashResult hash_file(const char *path, U8 *output)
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

static void hash_file_and_print(const char *path)
{
    U8 output[BLAKE3_OUT_LEN];
    if (hash_file(path, output) != FASH_OK)
        return;
    printf("%s%s", path, seperator);
    for (size_t i = 0; i < BLAKE3_OUT_LEN; i++) {
        printf("%02x", output[i]);
    }
    putchar('\n');
}

int main(int argc, char *argv[])
{
    int i;
    for (i = 1; i < argc; ++i) {
        const char *current_arg = argv[i];
        if (strcmp(current_arg, "-h") == 0) {
            with_hidden = true;
        } else if (strcmp(current_arg, "-s") == 0) {
            seperator = strdup(argv[++i]);
        } else if (strcmp(current_arg, "-d") == 0) {
            depth = atoi(argv[++i]);
        } else {
            break;
        }
    }

    if (i == argc) {
        const char *help =
            "Usage: fash [-h] [-s seperator] [-d depth] path [paths...]\n"
            "   -h      include hidden directories and files.\n"
            "           default is false\n\n"
            "   -s      seperator between file name and it\'s hash.\n"
            "           default is \' :: \'\n\n"
            "   -d      depth of recursion while traversing directories.\n"
            "           negative number means infinite recursion.\n"
            "           default is 1";
        puts(help);
        return 1;
    }

    for (; i < argc; ++i) {
        const char *path = argv[i];

#ifdef PLATFORM_WINDOWS
        DWORD attributes = GetFileAttributes(path);
        if (attributes & FILE_ATTRIBUTE_ARCHIVE) {
            hash_file_and_print(path);
        } else if (attributes & FILE_ATTRIBUTE_DIRECTORY) {
            dirwalk(path, depth, with_hidden, hash_file_and_print);
        }
#else
        struct stat s;
        if (stat(path, &s) != 0) {
            perror("stat");
            continue;
        }

        switch (s.st_mode & S_IFMT) {
        case S_IFDIR:
            dirwalk(path, depth, with_hidden, hash_file_and_print);
            break;

        case S_IFREG:
            hash_file_and_print(path);
            break;

        default:
            fprintf(stderr, "[ERROR] path is not a directory nor a regular file");
        }
#endif
    }

    return FASH_OK;
}
