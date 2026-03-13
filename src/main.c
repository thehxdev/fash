#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <assert.h>
#include <sys/stat.h>

#include "core.h"
#include "hash.h"
#include "dirwalk.h"

static char seperator[64] = " :: ";
static int depth = 1, with_hidden = false;

static void hash_file_and_print(const char *path);
static void usage(void) {
    const char *help =
        "Usage: fash [-h] [-s seperator] [-r depth] path [paths...]\n"
        "   -h      include hidden directories and files.\n"
        "           default is false\n\n"
        "   -s      seperator between file name and it\'s hash.\n"
        "           default is \' :: \'\n\n"
        "   -r      depth of recursion while traversing directories.\n"
        "           negative number means infinite recursion.\n"
        "           default is 1";
    puts(help);
}

int main(int argc, char *argv[]) {
    char opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, ":r:s:h")) != -1) {
        switch (opt) {
            case 'r':
                depth = atoi(optarg);
                break;

            case 's':
                strncpy(seperator, optarg, sizeof(seperator) - 1);
                break;

            case 'h':
                with_hidden = true;
                break;

            case ':':
                fprintf(stderr, "[ERROR] -%c flag needs an argument\n", optopt);
                usage();
                return 1;

            case '?':
                fprintf(stderr, "[ERROR] invalid command line flag: -%c\n", optopt);
                usage();
                return 1;
        }
    }

    if (argc == optind) {
        usage();
        return 1;
    }

    for (int i = optind; i < argc; i++) {
        const char *path = argv[i];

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
    }

    return FASH_OK;
}

static void hash_file_and_print(const char *path) {
    byte output[HASH_OUT_LEN];
    if (hash_file(path, output) != FASH_OK)
        return;

    printf("%s%s", path, seperator);
    for (size_t i = 0; i < HASH_OUT_LEN; i++) {
        printf("%02x", output[i]);
    }
    putchar('\n');
}
