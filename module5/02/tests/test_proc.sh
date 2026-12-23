#!/usr/bin/env bash
set -euo pipefail

KO_PATH="${1:?Usage: test_proc.sh <path-to-proc_comm.ko>}"
PROC_PATH="/proc/eltex_proc"
MODULE_NAME="proc_comm"
DEFAULT_MESSAGE="Hello from module5 proc!"
CUSTOM_MESSAGE="Hello from userspace: task 2 works"
MAX_TEXT_LENGTH=$((4096 - 1))

cleanup() {
  if lsmod | awk '{print $1}' | grep -qx "$MODULE_NAME"; then
    rmmod "$MODULE_NAME"
  fi
}
trap cleanup EXIT

cleanup
insmod "$KO_PATH"

test -e "$PROC_PATH"
echo "PASS: $PROC_PATH created"

initial="$(cat "$PROC_PATH")"
test "$initial" = "$DEFAULT_MESSAGE"
echo "PASS: initial read -> $initial"

printf '%s' "$CUSTOM_MESSAGE" > "$PROC_PATH"
read_back="$(cat "$PROC_PATH")"
test "$read_back" = "$CUSTOM_MESSAGE"
echo "PASS: write/read -> $read_back"

printf '%s' "$CUSTOM_MESSAGE" | tee "$PROC_PATH" > /dev/null
tee_read_back="$(cat "$PROC_PATH")"
test "$tee_read_back" = "$CUSTOM_MESSAGE"
echo "PASS: pipe write/read -> $tee_read_back"

written_long="$(python3 -c "
import os
fd = os.open('$PROC_PATH', os.O_WRONLY)
try:
    print(os.write(fd, b'A' * 5000))
finally:
    os.close(fd)
")"
test "$written_long" -eq "$MAX_TEXT_LENGTH"
long_len="$(wc -c < "$PROC_PATH")"
test "$long_len" -eq "$MAX_TEXT_LENGTH"
echo "PASS: oversized write (5000 bytes) accepted $written_long and stored $long_len bytes safely"

rmmod "$MODULE_NAME"
test ! -e "$PROC_PATH"
echo "PASS: $PROC_PATH removed on module unload"
