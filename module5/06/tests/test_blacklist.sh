#!/usr/bin/env bash
set -euo pipefail

KO_PATH="${1:?Usage: test_blacklist.sh <path-to-ip_blacklist.ko> [IP_A] [IP_B]}"
PROC_PATH="/proc/ip_blacklist"
MODULE_NAME="ip_blacklist"
IP_A="${2:-1.1.1.1}"
IP_B="${3:-8.8.8.8}"

for addr in "$IP_A" "$IP_B"; do
  case "$addr" in
    127.*)
      echo "Refusing to test on loopback $addr (breaks VS Code / WSL localhost)" >&2
      exit 1
      ;;
  esac
done

cleanup() {
  if lsmod | awk '{print $1}' | grep -qx "$MODULE_NAME"; then
    rmmod "$MODULE_NAME"
  fi
}
trap cleanup EXIT

ping_ok() {
  ping -c 2 -W 1 "$1" >/dev/null 2>&1
}

ping_blocked() {
  if ping -c 2 -W 1 "$1" >/dev/null 2>&1; then
    return 1
  fi
  return 0
}

cleanup
insmod "$KO_PATH"

test -f "$PROC_PATH"
echo "PASS: proc file $PROC_PATH created"

test ! -s "$PROC_PATH"
echo "PASS: initial blacklist is empty"

ping_ok "$IP_A"
ping_ok "$IP_B"
echo "PASS: baseline both $IP_A and $IP_B reachable"

echo "add $IP_A" > "$PROC_PATH"
grep -qx "$IP_A" "$PROC_PATH"
test "$(wc -l < "$PROC_PATH")" -eq 1
echo "PASS: added $IP_A, listed in proc"

ping_blocked "$IP_A"
echo "PASS: ping to blacklisted $IP_A dropped"

ping_ok "$IP_B"
echo "PASS: non-blacklisted $IP_B still reachable (selective filtering)"

echo "add $IP_B" > "$PROC_PATH"
test "$(wc -l < "$PROC_PATH")" -eq 2
ping_blocked "$IP_B"
echo "PASS: both addresses blocked once both listed"

if echo "add $IP_A" > "$PROC_PATH" 2>/dev/null; then
  echo "FAIL: duplicate add accepted" >&2
  exit 1
fi
echo "PASS: duplicate add rejected"

for bad_cmd in "add 999.1.1.1" "add 10.0.0.256" "foo 8.8.8.8" "add" "add 1.2.3.4 extra"; do
  if echo "$bad_cmd" > "$PROC_PATH" 2>/dev/null; then
    echo "FAIL: invalid command accepted: $bad_cmd" >&2
    exit 1
  fi
done
echo "PASS: invalid commands and IP addresses rejected"

echo "del $IP_A" > "$PROC_PATH"
ping_ok "$IP_A"
ping_blocked "$IP_B"
echo "PASS: removing $IP_A restored its traffic while $IP_B still blocked"

if echo "del $IP_A" > "$PROC_PATH" 2>/dev/null; then
  echo "FAIL: removing missing address accepted" >&2
  exit 1
fi
echo "PASS: removing missing address rejected"

echo "remove $IP_B" > "$PROC_PATH"
test ! -s "$PROC_PATH"
ping_ok "$IP_B"
echo "PASS: remove synonym works and traffic restored for $IP_B"

dmesg | grep "ip_blacklist: dropped outgoing packet" | tail -n 5

rmmod "$MODULE_NAME"
test ! -e "$PROC_PATH"
echo "PASS: proc file removed on module unload"
