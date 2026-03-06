#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <assert.h>
#include <sys/stat.h>
#include <sys/mman.h>

#include <blake3.h>

#include "core.h"
#include "hash.h"

int hash_file(const char *path, byte *output) {
    size_t fsize = 0;
    int rc = FASH_ERR;
    byte *content = NULL;

    blake3_hasher hasher;
    blake3_hasher_init(&hasher);

    struct stat s;
    if (stat(path, &s) != 0) {
        perror("stat");
        goto ret;
    }

    fsize = s.st_size;
    if (fsize == 0)
        goto ret;

    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror("open");
        goto ret;
    }

    content = (byte*)mmap(NULL, fsize, PROT_READ, MAP_PRIVATE | MAP_FILE, fd, 0);
    if (content == MAP_FAILED) {
        perror("mmap");
        goto ret_close_fd;
    }

    blake3_hasher_update(&hasher, content, fsize);
    blake3_hasher_finalize(&hasher, output, BLAKE3_OUT_LEN);

    rc = FASH_OK;
    munmap(content, fsize);

ret_close_fd:
    close(fd);
ret:
    return rc;
}
