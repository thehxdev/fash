#ifndef _FASH_DIRWALK_H_
#define _FASH_DIRWALK_H_

typedef void(*dirwalk_callback_t)(const char *parent, const char *name);

void dirwalk(const char *path, int depth, int with_hidden, dirwalk_callback_t callback);

#endif // _FASH_DIRWALK_H_
