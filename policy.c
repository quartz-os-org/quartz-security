#define _GNU_SOURCE
#include "policy.h"
#include "local.h"

#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

struct approval {
    pid_t pid;
    uid_t uid;
    int pidfd;
    time_t expires;
};

static struct approval approvals[16];

static bool live(struct approval *entry, time_t now)
{
    if (!entry->pid)
        return false;
    struct pollfd process = {.fd = entry->pidfd, .events = POLLIN};
    if (entry->expires > now && poll(&process, 1, 0) == 0)
        return true;
    close(entry->pidfd);
    entry->pid = 0;
    return false;
}

quartz_result corundum_policy_check(uid_t peer_uid, pid_t peer_pid, const char *action,
                                   bool consume)
{
    if (!action || (strcmp(action, QUARTZ_LOCAL_POLICY_ACCOUNTS) &&
                    strcmp(action, QUARTZ_LOCAL_POLICY_PARENTAL) &&
                    strcmp(action, QUARTZ_LOCAL_POLICY_HOSTNAME)))
        return QUARTZ_INVALID;
    if (peer_uid == 0)
        return QUARTZ_OK;
    if (strcmp(action, QUARTZ_LOCAL_POLICY_HOSTNAME))
        return QUARTZ_DENIED;
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) < 0)
        return QUARTZ_UNAVAILABLE;
    for (size_t i = 0; i < sizeof approvals / sizeof approvals[0]; ++i) {
        struct approval *entry = &approvals[i];
        if (live(entry, now.tv_sec) && peer_pid == entry->pid && peer_uid == entry->uid) {
            if (consume) {
                close(entry->pidfd);
                entry->pid = 0;
            }
            return QUARTZ_OK;
        }
    }
    return QUARTZ_DENIED;
}

quartz_result corundum_policy_approve(uid_t peer_uid, pid_t target, const char *action)
{
    if (peer_uid != 0)
        return QUARTZ_DENIED;
    if (target <= 1 || strcmp(action, QUARTZ_LOCAL_POLICY_HOSTNAME))
        return QUARTZ_INVALID;

    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) < 0)
        return QUARTZ_UNAVAILABLE;
    struct approval *slot = NULL;
    for (size_t i = 0; i < sizeof approvals / sizeof approvals[0]; ++i) {
        struct approval *entry = &approvals[i];
        if (!live(entry, now.tv_sec)) {
            if (!slot)
                slot = entry;
        } else if (entry->pid == target) {
            slot = entry;
            break;
        }
    }
    if (!slot)
        return QUARTZ_UNAVAILABLE;

    int fd = (int)syscall(SYS_pidfd_open, target, 0);
    if (fd < 0)
        return QUARTZ_NOT_FOUND;
    char path[64];
    snprintf(path, sizeof path, "/proc/%ld", (long)target);
    struct stat credentials;
    struct pollfd process = {.fd = fd, .events = POLLIN};
    if (stat(path, &credentials) < 0 || poll(&process, 1, 0) != 0) {
        close(fd);
        return QUARTZ_NOT_FOUND;
    }
    if (slot->pid)
        close(slot->pidfd);
    *slot = (struct approval){target, credentials.st_uid, fd, now.tv_sec + 60};
    return QUARTZ_OK;
}
