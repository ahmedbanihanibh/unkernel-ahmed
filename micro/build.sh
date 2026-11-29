#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
. "$root/kernel/tools/env.sh"
need_zig

out="${KW_MICRO_OUT:-$build/micro}"
limit="${ML64_MAX_BYTES:-65536}"
mkdir -p "$out"

"$zig" cc \
  -target aarch64-linux-musl \
  -mcpu=generic \
  -nostdlib -static \
  -Oz -ffreestanding -fno-builtin -fno-stack-protector -fno-pie \
  -fvisibility=hidden -ffunction-sections -fdata-sections \
  -Wl,-e,_start -Wl,--gc-sections -Wl,--strip-all -Wl,--build-id=none \
  -o "$out/ml64sh" "$root/micro/shell.c"

bytes="$(wc -c < "$out/ml64sh" | tr -d ' ')"
if (( bytes > limit )); then
  echo "ml64sh is $bytes bytes; budget is $limit bytes" >&2
  exit 1
fi

if command -v readelf >/dev/null 2>&1; then
  machine="$(readelf -h "$out/ml64sh" | sed -n 's/^[[:space:]]*Machine:[[:space:]]*//p')"
  case "$machine" in
    AArch64*) ;;
    *) echo "expected AArch64 ELF, got: $machine" >&2; exit 1 ;;
  esac
  if readelf -Ws "$out/ml64sh" | grep -Eq 'UND[[:space:]]+[^[:space:]]'; then
    echo "ml64sh has unresolved symbols; expected a freestanding ELF" >&2
    exit 1
  fi
fi

printf 'ml64sh: %s bytes (limit: %s bytes)\n' "$bytes" "$limit"
printf 'output: %s\n' "$out/ml64sh"
