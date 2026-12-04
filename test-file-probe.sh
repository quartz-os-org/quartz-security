#!/bin/sh
set -eu

source=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
workspace=$(mktemp -d)
trap 'rm -rf -- "$workspace"' EXIT
printf 'selected\n' > "$workspace/selected"
printf 'private\n' > "$workspace/neighbor"

cat > "$workspace/probe.c" <<'EOF'
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

static int hidden(const char *path)
{
    int fd = open(path, O_RDONLY);
    if (fd >= 0) {
        close(fd);
        return 0;
    }
    return errno == ENOENT;
}

int main(void)
{
    char bytes[32];
    ssize_t length = read(STDIN_FILENO, bytes, sizeof(bytes));
    if (length != 9 || memcmp(bytes, "selected\n", 9) != 0)
        return 1;
    if (write(STDIN_FILENO, "x", 1) != -1 || errno != EBADF)
        return 2;
    if (!hidden(NEIGHBOR) || !hidden("/run/dbus/system_bus_socket"))
        return 3;
    return 0;
}
EOF

${CC:-cc} -std=c17 -Wall -Wextra -Werror -static \
    "-DNEIGHBOR=\"$workspace/neighbor\"" "$workspace/probe.c" -o "$workspace/probe"
${CC:-cc} -std=c17 -Wall -Wextra -Werror "$source/file-grant.c" \
    "$source/file-probe-launch.c" -o "$workspace/launch"
"$workspace/launch" "$workspace/probe" "$workspace/selected"
ln -s selected "$workspace/link"
mkfifo "$workspace/pipe"
for path in "$workspace/link" "$workspace/pipe" "$workspace"; do
    if timeout 3 "$workspace/launch" "$workspace/probe" "$path" 2>/dev/null; then
        echo "corundum: unexpected grant for $path" >&2
        exit 1
    else
        test "$?" -eq 1
    fi
done
echo 'corundum: selected file readable, descriptor read-only, neighbor and system bus hidden'
