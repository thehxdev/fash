#include "base.h"

C_LINKAGE_BEGIN

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include <blake3.h>

typedef enum {
    FASH_OK,
    FASH_ERR,
} FashResult;

#ifdef PLATFORM_WINDOWS
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include "platform_win32.c"
#else
    #include <fcntl.h>
    #include <unistd.h>
    #include <dirent.h>
    #include <sys/stat.h>
    #include <sys/mman.h>
    #include "platform_unix.c"
#endif

#include "base.c"
#include "main.c"

C_LINKAGE_END
