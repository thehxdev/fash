#ifndef _FASH_HASH_H_
#define _FASH_HASH_H_

#include "core.h"
#include <blake3.h>

#define HASH_OUT_LEN BLAKE3_OUT_LEN

int hash_file(const char *path, byte *output);

#endif // _FASH_HASH_H_
