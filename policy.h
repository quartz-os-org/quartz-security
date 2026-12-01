#ifndef CORUNDUM_POLICY_H
#define CORUNDUM_POLICY_H

#include "quartz.h"
#include <stdbool.h>
#include <sys/types.h>

/* The base service supplies the authenticated peer UID. */
quartz_result corundum_policy_check(uid_t peer_uid, pid_t peer_pid, const char *action,
                                   bool consume);
quartz_result corundum_policy_approve(uid_t peer_uid, pid_t target, const char *action);

#endif
