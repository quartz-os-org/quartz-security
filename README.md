# corundum

corundum is the proposed quartz security system. It has two jobs:
start applications in confinement and broker access to resources.
Kernel enforcement also constrains privileged services in the base.

The first design uses a common set of permission requests for local
and repository gems. The launcher provides the read-only bundle and a
private writable directory. The broker associates grants with the app
and launch instance. Desktop prompts use plain terms such as opening
one file or using a microphone.

For whole-system confinement, use enforcing SELinux with a small set of
service roles. For the app sandbox, use existing Linux isolation and
filtering facilities. corundum owns the policy and the broker interface.
The kernel and the destination service enforce the relevant access
checks. If required confinement cannot be applied, launch fails.

The first test lets a native app read one file selected in GNOME through
mica. It verifies that the app cannot read a neighboring file, reach the
host service bus, or share the grant with an unrelated app. Closing the
app ends the grant. Whole-system confinement, Wine and Proton integration,
and the Waydroid boundary need their own tests.

## GNOME and CLI integration

GNOME presents trusted permission prompts, shows which apps have access
to sensitive resources, and lets users review and revoke remembered
grants. The quartz CLI lists and manages the same grants and reports
denied requests using the same app identity and resource names.

Both clients use the same corundum authorization and policy service.
corundum owns grant state and enforcement. If revoking access requires
restarting an app to close a resource it already holds, both clients
report that requirement.

The first implemented policy check covers account administration and
parental controls administration. quartz-core gets the caller UID from
Linux socket credentials and asks corundum for a decision. The baseline
policy permits UID 0 and denies ordinary callers. This query neither
changes account data nor issues a reusable grant. Desktop authorization
prompts and per-session grants remain pending.

The running hostname is the first protected write exposed through
libquartz. A root approval agent can approve it for one process. corundum
binds approval to the process and its UID, keeps a pidfd to detect exit,
and expires it after 60 seconds. quartz-core consumes the approval when
attempting the validated write. This grant is scoped to hostname changes.

[quartz project index](https://github.com/quartz-os-org/quartz)
