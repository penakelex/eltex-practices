#!/usr/bin/env bash
set -euo pipefail

KO_PATH="${1:?Usage: test_kbleds.sh <path-to-kbleds.ko>}"
SYSFS_DIR="/sys/kernel/kbleds"
MASK_FILE="$SYSFS_DIR/mask"
STATUS_FILE="$SYSFS_DIR/ioctl_status"
MODULE_NAME="kbleds"

cleanup() {
  if [ -w "$MASK_FILE" ]; then
    echo 0 > "$MASK_FILE" 2>/dev/null || true
  fi
  if lsmod | awk '{print $1}' | grep -qx "$MODULE_NAME"; then
    rmmod "$MODULE_NAME"
  fi
}
trap cleanup EXIT

cleanup
insmod "$KO_PATH"

test -f "$MASK_FILE" && test -f "$STATUS_FILE"
echo "PASS: sysfs files created ($MASK_FILE, $STATUS_FILE)"

initial="$(cat "$MASK_FILE")"
test "$initial" = "0"
echo "PASS: initial mask is 0"

for value in 1 2 4 7 3 6 5; do
  echo "$value" > "$MASK_FILE"
  read_back="$(cat "$MASK_FILE")"
  test "$read_back" = "$value"
  sleep 1.2
  status="$(cat "$STATUS_FILE")"
  test "$status" = "0"
  echo "PASS: mask=$value applied, KDSETLED ioctl status=$status"
done

echo 0 > "$MASK_FILE"
sleep 0.2
test "$(cat "$MASK_FILE")" = "0"
test "$(cat "$STATUS_FILE")" = "0"
echo "PASS: mask=0 stopped blinking and restored LEDs"

for bad in -1 8 99 notanumber; do
  if echo "$bad" > "$MASK_FILE" 2>/dev/null; then
    echo "FAIL: invalid mask '$bad' was accepted" >&2
    exit 1
  fi
done
echo "PASS: invalid masks rejected"

rmmod "$MODULE_NAME"
test ! -d "/sys/kernel/kbleds"
echo "PASS: sysfs directory removed on module unload"
