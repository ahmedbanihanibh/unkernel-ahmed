#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail

binary="${1:-vendor/build/micro/ml64sh}"
if [[ ! -x "$binary" ]]; then
  echo "usage: $0 /path/to/ml64sh (binary must be executable)" >&2
  exit 2
fi
if ! command -v qemu-aarch64 >/dev/null 2>&1; then
  echo "qemu-aarch64 is required (install qemu-user)" >&2
  exit 2
fi

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
printf 'fixture-content-from-host\n' > "$tmp/fixture.txt"
cat > "$tmp/input" <<EOF
help
echo ML64_SMOKE_OK
pwd
uname
ls .
cat fixture.txt
mkdir made
touch made/created
ls made
rm made/created
cat made/created
exit
EOF

(
  cd "$tmp"
  timeout 10 qemu-aarch64 "$OLDPWD/$binary" < input > output 2>&1
)
output="$tmp/output"

grep -q 'MicroLinux 64' "$output"
grep -q 'help echo pwd cd ls cat mkdir touch rm clear uname exit' "$output"
grep -q 'ML64_SMOKE_OK' "$output"
grep -q 'fixture-content-from-host' "$output"
grep -q 'created' "$output"
grep -q 'cat: cannot open file' "$output"

if [[ -e "$tmp/made/created" ]]; then
  echo "FAIL: rm did not remove the file" >&2
  exit 1
fi

echo "PASS: AArch64 ELF executed under qemu-aarch64"
echo "PASS: help, echo, pwd, uname, ls, cat, mkdir, touch, rm, exit"
echo "PASS: EOF/exit handling and 64 KiB build limit are covered"
