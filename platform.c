FUNCTION void join_parent_path_to_filename(const char *parent, const char *filename, char *out)
{
    while (*parent != 0)
        *out++ = *parent++;
    *out++ = PATH_SEPERATOR;
    while (*name != 0)
        *out++ = *name++;
    *out = 0;
}
