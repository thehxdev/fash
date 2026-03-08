#ifndef _FASH_DIRWALK_H_
#define _FASH_DIRWALK_H_

typedef void(*dirwalk_callback_t)(const char *path);

// This function assumes that `buf` can hold both `parent` and `name` strings
// with a single '/' character in between and final null terminator.
void path_parent_name_join(char *restrict buf, const char *restrict parent, const char *restrict name);

void dirwalk(const char *path, int depth, int with_hidden, dirwalk_callback_t callback);

#endif // _FASH_DIRWALK_H_
