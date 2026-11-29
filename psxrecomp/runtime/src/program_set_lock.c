/* program_set_lock.c — see program_set_lock.h. */

#include "program_set_lock.h"

#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static HANDLE s_lock = INVALID_HANDLE_VALUE;
#else
#include <errno.h>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
static int s_lock = -1;
#endif

int psx_program_set_lock_acquire(const char *saves_dir)
{
    char path[1200];
    size_t n;

    if (!saves_dir || !saves_dir[0]) return -1;
    n = strlen(saves_dir);
    if (n + sizeof(PSX_PROGRAM_SET_LOCK_NAME) + 2u > sizeof(path)) return -1;
    snprintf(path, sizeof(path), "%s%s%s", saves_dir,
             (saves_dir[n - 1] == '/' || saves_dir[n - 1] == '\\') ? "" : "/",
             PSX_PROGRAM_SET_LOCK_NAME);

#if defined(_WIN32)
    if (s_lock != INVALID_HANDLE_VALUE) return 1;
    /* TOTO: share mode 0 alone gives exclusivity while the handle lives.
     * No DELETE_ON_CLOSE: a file still being deleted (an antivirus or sync
     * client holding it a moment after the previous game closed) makes the
     * open fail with ACCESS_DENIED, which refused the game outright. The
     * small file simply stays in saves\. Transient failures are retried
     * for about two seconds before giving up. */
    {
        DWORD err = 0;
        int attempt;
        for (attempt = 0; attempt < 20; ++attempt) {
            s_lock = CreateFileA(path, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS,
                                 FILE_ATTRIBUTE_NORMAL, NULL);
            if (s_lock != INVALID_HANDLE_VALUE) return 1;
            err = GetLastError();
            if (err != ERROR_SHARING_VIOLATION && err != ERROR_ACCESS_DENIED &&
                err != ERROR_LOCK_VIOLATION)
                break;
            Sleep(100);
        }
        fprintf(stderr, "psxrecomp: program-set lock %s failed (Windows error %lu)\n",
                path, (unsigned long)err);
        return err == ERROR_SHARING_VIOLATION ? 0 : -1;
    }
#else
    if (s_lock >= 0) return 1;
    int flags = O_CREAT | O_RDWR;
#ifdef O_CLOEXEC
    flags |= O_CLOEXEC;
#endif
    s_lock = open(path, flags, 0644);
    if (s_lock < 0) return -1;
    /* A menu relaunch uses execv: the new process must acquire its own lock,
     * not inherit an untracked descriptor that makes it lock itself out. */
    if (fcntl(s_lock, F_SETFD, FD_CLOEXEC) == -1) {
        close(s_lock);
        s_lock = -1;
        return -1;
    }
    if (flock(s_lock, LOCK_EX | LOCK_NB) == 0) return 1;
    {
        const int held = (errno == EWOULDBLOCK);
        close(s_lock);
        s_lock = -1;
        return held ? 0 : -1;
    }
#endif
}
