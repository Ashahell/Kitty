// fs.cpp — M3b D111: one-directory creation and file removal through
// dos.library only (no libc file calls). Neither call creates parents.
// <clib/dos_protos.h> is the function interface (not proto/dos.h's per-call
// inline vectors): the link then carries real CreateDir/DeleteFile symbols,
// resolved from libdos.a and visible to the S-aros-m3a readelf check.
#include <dos/dos.h>
#include <clib/dos_protos.h>
#include "platform.h"

bool pl_make_dir(Plat&, const char* path) {
    if (!path || !path[0]) return false;
    BPTR lock = CreateDir((CONST_STRPTR)path);
    if (lock) {
        UnLock(lock);
        return true;
    }
    /* CreateDir also fails when the directory is already there. Examine the
     * object itself: only a positive fib_DirEntryType is a directory. */
    BPTR l = Lock((CONST_STRPTR)path, SHARED_LOCK);
    if (!l) return false;
    struct FileInfoBlock* fib = (struct FileInfoBlock*)AllocDosObject(DOS_FIB, 0);
    if (!fib) {
        UnLock(l);
        return false;
    }
    bool dir = Examine(l, fib) != 0 && fib->fib_DirEntryType > 0;
    FreeDosObject(DOS_FIB, fib);
    UnLock(l);
    return dir;
}

bool pl_delete_file(Plat&, const char* path) {
    if (!path || !path[0]) return false;
    if (DeleteFile((CONST_STRPTR)path)) return true;
    /* Read IoErr immediately: it is the failing call's error, not a later one. */
    return IoErr() == ERROR_OBJECT_NOT_FOUND;
}
