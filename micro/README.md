# MicroLinux 64

MicroLinux 64 is an experimental minimal userland for [Unkernel](https://github.com/pithings/unkernel). It keeps Unkernel's real Linux kernel and AArch64 guest ABI; it does not replace Linux with a terminal simulator.

## First milestone

Build `ml64sh`, a freestanding AArch64 Linux ELF shell that uses Linux syscalls directly and has no libc or BusyBox dependency. The shell is initially built as a separate experiment: Unkernel's existing BusyBox-based PID 1 and base initramfs remain unchanged until the new binary has been built and boot-tested.

## Size budget

The initial 64 KiB budget applies to the `ml64sh` ELF file only. It does **not** include the Linux kernel, Unkernel WebAssembly runtime, initramfs, or browser assets. Report those sizes independently; do not call the complete OS 64 KiB.

## Build

From the repository root:

```sh
./setup.sh
./micro/build.sh
```

Output: `vendor/build/micro/ml64sh`.

Override output and limit:

```sh
KW_MICRO_OUT=/tmp/micro ML64_MAX_BYTES=65536 ./micro/build.sh
```

The script uses the repository's pinned Zig toolchain and targets the AArch64 Linux userspace ABI used by Unkernel's guest.

## Built-ins in this first version

- `help`, `exit`
- `echo`, `pwd`, `cd`
- `ls`, `cat`
- `mkdir`, `touch`, `rm`
- `clear`, `uname`

This first milestone intentionally omits pipelines, job control, globbing, environment expansion, and external command execution.

## Integration plan

1. Build the standalone ELF.
2. Verify its architecture, undefined symbols, and exact byte size.
3. Add it to a separate experimental initramfs alongside the current base.
4. Boot through Unkernel's existing `kw.root=base` path.
5. Switch the experimental image's console entry to `ml64sh` only after it passes smoke tests.
6. Keep the current BusyBox boot path available as a fallback.

## Status

Source scaffold only until built and booted in the actual Unkernel guest. No size or boot-time result is claimed before measurement.
