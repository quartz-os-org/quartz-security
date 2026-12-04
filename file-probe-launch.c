#define _POSIX_C_SOURCE 200809L

#include "file-grant.h"

#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    if (argc != 3 || argv[1][0] != '/') {
        fprintf(stderr, "Usage: %s ABSOLUTE_STATIC_TEST_APP SELECTED_FILE\n", argv[0]);
        return 2;
    }

    int fd = corundum_open_selected_file(argv[2]);
    if (fd == -1) {
        perror("corundum: selected file");
        return 1;
    }

    /* Transfer just the selected descriptor to the test app as stdin. */
    if (dup2(fd, STDIN_FILENO) == -1 || fcntl(STDIN_FILENO, F_SETFD, 0) == -1) {
        perror("corundum: grant descriptor");
        return 1;
    }
    if (fd != STDIN_FILENO)
        close(fd);

    execl("/usr/bin/bwrap", "bwrap", "--unshare-all", "--unshare-user",
          "--disable-userns", "--cap-drop", "ALL", "--new-session",
          "--die-with-parent", "--clearenv", "--dev", "/dev", "--proc", "/proc",
          "--tmpfs", "/tmp", "--dir", "/run", "--ro-bind", argv[1], "/probe",
          "--", "/probe", (char *)NULL);
    perror("corundum: start confinement");
    return 1;
}
