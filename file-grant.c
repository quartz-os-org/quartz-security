#define _POSIX_C_SOURCE 200809L

#include "file-grant.h"

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

int corundum_open_selected_file(const char *path)
{
    /* Validate the opened object so a path replacement cannot change the grant. */
    int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (fd == -1)
        return -1;

    struct stat info;
    int status = fstat(fd, &info);
    if (status == -1 || !S_ISREG(info.st_mode)) {
        int error = status == -1 ? errno : EINVAL;
        close(fd);
        errno = error;
        return -1;
    }
    return fd;
}
