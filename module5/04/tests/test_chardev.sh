#!/usr/bin/env bash
set -euo pipefail

KO_PATH="${1:?Usage: test_chardev.sh <path-to-chardev.ko>}"
DEV_PATH="/dev/chardev"
MODULE_NAME="chardev"
DEFAULT_MESSAGE="Hello from char device!"
CUSTOM_MESSAGE="Hello from userspace via chardev"
MAX_TEXT_LENGTH=$((4096 - 1))

cleanup() {
  if lsmod | awk '{print $1}' | grep -qx "$MODULE_NAME"; then
    rmmod "$MODULE_NAME"
  fi
}
trap cleanup EXIT

cleanup
insmod "$KO_PATH"

test -c "$DEV_PATH"
echo "PASS: character device $DEV_PATH created"

mode="$(stat -c '%a' "$DEV_PATH")"
test "$mode" = "666"
echo "PASS: device permissions are $mode"

initial="$(cat "$DEV_PATH")"
test "$initial" = "$DEFAULT_MESSAGE"
echo "PASS: initial read -> $initial"

printf '%s' "$CUSTOM_MESSAGE" > "$DEV_PATH"
read_back="$(cat "$DEV_PATH")"
test "$read_back" = "$CUSTOM_MESSAGE"
echo "PASS: write/read -> $read_back"

if command -v setpriv >/dev/null 2>&1; then
  setpriv --reuid=65534 --regid=65534 --clear-groups \
    sh -c "echo 'written by non-root nobody' > $DEV_PATH"
  nonroot_read="$(cat "$DEV_PATH")"
  test "$nonroot_read" = "written by non-root nobody"
  echo "PASS: unprivileged write/read works"
fi

written_long="$(python3 -c "
import os
fd = os.open('$DEV_PATH', os.O_WRONLY)
try:
    print(os.write(fd, b'B' * 5000))
finally:
    os.close(fd)
")"
test "$written_long" -eq "$MAX_TEXT_LENGTH"
long_len="$(wc -c < "$DEV_PATH")"
test "$long_len" -eq "$MAX_TEXT_LENGTH"
echo "PASS: oversized write (5000 bytes) truncated safely to $long_len bytes"

rmmod "$MODULE_NAME"
test ! -e "$DEV_PATH"
echo "PASS: $DEV_PATH removed on module unload"
