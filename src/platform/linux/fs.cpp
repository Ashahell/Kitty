// fs.cpp — M3b D111: the two POSIX file-tree calls the save module needs, kept
// out of plat.cpp so t-save can link them without the window/Vulkan code.
// Neither call creates parents; a missing parent is simply a refusal.
#include <cerrno>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "platform.h"

bool pl_make_dir(Plat&, const char* path) {
    if (!path || !path[0]) return false;
    if (mkdir(path, 0755) == 0) return true;
    if (errno != EEXIST) return false;
    struct stat st;
    if (stat(path, &st) != 0) return false;
    return S_ISDIR(st.st_mode) != 0;
}

bool pl_delete_file(Plat&, const char* path) {
    if (!path || !path[0]) return false;
    if (unlink(path) == 0) return true;
    return errno == ENOENT;
}
