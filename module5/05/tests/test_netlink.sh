#!/usr/bin/env bash
set -euo pipefail

KO_PATH="${1:?Usage: test_netlink.sh <path-to-nl_exchange.ko> <path-to-nl_client>}"
CLIENT_BIN="${2:?Usage: test_netlink.sh <path-to-nl_exchange.ko> <path-to-nl_client>}"
MODULE_NAME="nl_exchange"
PROTOCOL_NUM="31"

cleanup() {
  rm -f /tmp/nl_test_a.log /tmp/nl_test_b.log
  if lsmod | awk '{print $1}' | grep -qx "$MODULE_NAME"; then
    rmmod "$MODULE_NAME"
  fi
}
trap cleanup EXIT

cleanup
insmod "$KO_PATH"

awk -v proto="$PROTOCOL_NUM" '$2 == proto { found = 1 } END { exit !found }' \
  /proc/net/netlink
echo "PASS: kernel netlink socket on protocol $PROTOCOL_NUM registered"

default_out="$("$CLIENT_BIN")"
echo "$default_out"
echo "$default_out" | grep -qF "Received from kernel: Kernel reply: Hello from userspace"
echo "PASS: default message exchange"

custom_msg="Custom ping from userspace"
custom_out="$("$CLIENT_BIN" "$custom_msg")"
echo "$custom_out"
echo "$custom_out" | grep -qF "Received from kernel: Kernel reply: $custom_msg"
echo "PASS: custom message round-trip"

multi_out="$("$CLIENT_BIN" "First part" "Second part")"
echo "$multi_out" | grep -qF "Received from kernel: Kernel reply: First part Second part"
echo "PASS: multi-argument message assembly"

if command -v setpriv >/dev/null 2>&1; then
  nonroot_out="$(setpriv --reuid=65534 --regid=65534 --clear-groups \
    "$CLIENT_BIN" "message from unprivileged uid")"
  echo "$nonroot_out"
  echo "$nonroot_out" | grep -qF "Received from kernel: Kernel reply: message from unprivileged uid"
  echo "PASS: unprivileged userspace client exchange"
fi

"$CLIENT_BIN" "parallel A" >/tmp/nl_test_a.log &
pid_a=$!
"$CLIENT_BIN" "parallel B" >/tmp/nl_test_b.log &
pid_b=$!
wait "$pid_a"
wait "$pid_b"
grep -qF "Kernel reply: parallel A" /tmp/nl_test_a.log
grep -qF "Kernel reply: parallel B" /tmp/nl_test_b.log
rm -f /tmp/nl_test_a.log /tmp/nl_test_b.log
echo "PASS: concurrent clients receive their own replies"

dmesg | grep "nl_exchange: received" | tail -n 3

rmmod "$MODULE_NAME"
if awk -v proto="$PROTOCOL_NUM" '$2 == proto { found = 1 } END { exit !found }' \
  /proc/net/netlink; then
  echo "FAIL: protocol $PROTOCOL_NUM still present after rmmod" >&2
  exit 1
fi

if "$CLIENT_BIN" "after unload" >/dev/null 2>&1; then
  echo "FAIL: client succeeded after module unload" >&2
  exit 1
fi
echo "PASS: socket released on unload, client fails cleanly when module absent"
