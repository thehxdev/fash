#include "base.h"

C_LINKAGE_BEGIN

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <blake3.h>

#include "base.c"

#ifdef PLATFORM_WINDOWS
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include "platform_win32.c"
#else
    #include <unistd.h>
    #include <dirent.h>
    #include <sys/stat.h>
    #include "platform_unix.c"
#endif

#include "main.c"

C_LINKAGE_END
