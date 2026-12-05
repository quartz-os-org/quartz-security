# corundum

corundum is the proposed quartz security system. It has two jobs:
start applications in confinement and broker access to resources.
Kernel enforcement also constrains privileged services in the base.

The first design uses a common set of permission requests for local
and repository gems. The launcher provides the read-only bundle and a
private writable directory. The broker associates grants with the app
and launch instance. Desktop prompts use plain terms such as opening
one file or using a microphone.

Official quartz images must meet their confinement requirements without
SELinux. Corundum owns the policy and the broker interface. The Linux
kernel and the destination service enforce access. If required confinement
cannot be applied, launch fails.

## Enforcement model

Use a small set of shipped profiles for gems, subsystem runners, and base
services. Each profile defines filesystem access, network access, devices,
service endpoints, and any Linux capabilities the process needs. Optional
runtime grants cover specific resources within the profile. Scheme can
declare system policy. The launcher consumes validated policy data.

Run gems and subsystem instances with private mount and process namespaces
and no ambient capabilities. Expose the required runtime read-only and give
each instance its own writable state. Omit direct network access when the
profile does not allow it. Use Landlock for additional path restrictions and
seccomp to reduce the system calls exposed by the kernel. Close inherited
descriptors except for the explicitly assigned inputs and service channels.
Allow applications to reach sensitive services through scoped endpoints.

Apply mandatory profiles to base services at launch as well. Give each
service a dedicated identity, limited filesystem access, a small capability
set, and only the endpoints it needs. Keep operations that require host
privilege in narrowly scoped helpers. The kernel, boot chain, launcher,
and privileged helpers are part of the trusted base. A service that cannot
be confined within that boundary blocks the supported configuration until
its privilege is reduced or it is isolated behind a stronger boundary.

Keep decisions explainable through the same API in the desktop and CLI.
For an access denial, report the app or service, operation, and applicable
profile or grant. Document limits where Linux enforcement operates at a
coarser boundary than the permission shown in the UI.

## Release evidence

Test the official image with SELinux disabled. Verify that gems cannot
read neighboring files, reach unauthorized services, or inherit another
instance's grants. Separately test that a confined base service cannot read
another service's private state or invoke an unauthorized privileged helper.
Verify that missing kernel features cause confinement to fail closed. Test
each supported subsystem against its actual devices and service channels.
These checks establish what quartz can claim for the supported image.

The first test lets a native app read one file selected in GNOME through
mica. It verifies that the app cannot read a neighboring file, reach the
host service bus, or share the grant with an unrelated app. Closing the
app ends the grant. Whole-system confinement, Wine and Proton integration,
and the Waydroid boundary need their own tests.

### File confinement smoke test

Run `sh test-file-probe.sh` on Linux with bubblewrap, unprivileged user
namespaces, and a C compiler with static libc available. The launcher gives
a static test binary one read-only descriptor inside a private mount and
network namespace. The test checks access to that descriptor and confirms
that the neighboring file and system bus socket path are absent. This is a
headless enforcement probe. `file-grant.h` is the internal opening interface.
It validates the opened regular file before returning a read-only descriptor.
The probe also checks that directories, final-component symlinks, and named
pipes are rejected.
The GNOME chooser, shared grant API, and gem launcher integration remain
separate steps toward the desktop test.

## GNOME and CLI integration

The public quartz API is the boundary between corundum and desktop
environments, the CLI, the gem manager, and subsystem runners. Corundum
owns policy and grant state. Callers can request access, inspect grants,
and revoke grants under the same authorization rules. The service derives
caller identity from the launch and authenticated connection. An app ID
supplied by a caller is a lookup hint and carries no authority.

GNOME presents trusted permission prompts, shows which apps have access
to sensitive resources, and lets users review and revoke remembered
grants. The quartz CLI lists and manages the same grants and reports
denied requests using the same app identity and resource names.

The quartz GNOME patch series removes Flatpak-specific permission items,
menus, and provider wiring from the reference image. It adds quartz-owned
permissions panels, prompts, and app actions backed by the corundum API.
Apply this in GNOME Settings and Software wherever those components expose
the affected controls. Inspect Shell for any matching controls before
patching it. Keep GNOME's general navigation and widgets. Another desktop
can build its own presentation against the same API. Headless operation
must remain available through the CLI.

Both clients use the same corundum authorization and policy service.
corundum owns grant state and enforcement. If revoking access requires
restarting an app to close a resource it already holds, both clients
report that requirement.

## Gems and subsystems

The gem manager verifies and registers bundles. The launcher gives corundum
the verified bundle identity and starts an isolated instance under its
policy. A gem can declare which permissions it needs. Each sensitive
operation still requires a policy decision or a grant issued to that
instance. Apply the same launch policy to gems opened from disk and gems
installed from vein. Use an open descriptor for a selected file wherever
the receiving app can use one.

The system manager installs and versions Wine, Proton, Waydroid, and Bash.
Give each runner a policy for its baseline kernel and service access. For a
gem using a subsystem, bind grants to the gem's launch instance and the
resolved runner version. Where the guest needs a path, provide a path scoped
to the selected resource inside that instance. Wine and Proton prefixes and
Waydroid storage need explicit ownership and isolation rules. Direct use of
a subsystem has its own policy and cannot inherit grants issued to a gem.

Verify that two gems sharing one runner receive independent grants. Then
test that a grant stays scoped when different runner versions are installed
side by side, and that ending a launch ends its temporary grants.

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

## Contributing

Read the [contribution guidelines](CONTRIBUTING.md) before proposing a change.

## License

Original quartz code and documentation in this repository are available under the [MIT License](LICENSE). Third-party material and upstream-derived patches remain subject to their applicable licenses and notices.
