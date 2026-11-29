# MicroLinux 64: manual benchmark protocol

No GitHub Actions or GitHub CI is used. All measurements are run manually on
the developer's machine and the raw output is retained with the benchmark
date, commit, host CPU, QEMU version, and Unkernel build configuration.

## 1. Build and record the executable

From the repository root:

```sh
./setup.sh --check
./micro/build.sh
wc -c vendor/build/micro/ml64sh
file vendor/build/micro/ml64sh
readelf -h vendor/build/micro/ml64sh
readelf -l vendor/build/micro/ml64sh
readelf -Ws vendor/build/micro/ml64sh
```

The build script fails if the ELF exceeds 65,536 bytes. Record the exact
`wc -c` result; do not report the 64 KiB target as achieved until a build
has completed successfully.

## 2. Shell smoke test

Install the host's AArch64 user-mode QEMU package (usually `qemu-user`), then:

```sh
./micro/test.sh vendor/build/micro/ml64sh
```

This checks the actual AArch64 ELF under QEMU, including help, echo, pwd,
uname, directory listing, file read, mkdir, touch, rm, and clean exit.
It is a userspace test, not a complete Unkernel browser boot test.

## 3. Benchmark the Unkernel guest separately

Unkernel already contains guest and emulator benchmarks. Use these as the
baseline so we do not invent a new, incomparable benchmark:

```sh
# Guest kernel/userspace benchmark; kwbench prints integer, memory, FP,
# syscall, clock and fork/exit measurements.
node js/cli.ts --append "console=hvc0 rdinit=/usr/bin/kwbench"

# Emulator AArch64 benchmark (native and wasm64 harness, median of 5 runs).
node test/kwemu-bench.mjs zig-out --reps 5 --median

# Existing package/shell workload benchmark (run inside a distro guest).
node js/cli.ts --mount test:/t --timeout 600 --input '{8}sh /t/guest-bench.sh\\n'
```

These measure different layers:
- `kwbench`: guest Linux execution and syscall performance.
- `kwemu-bench.mjs`: AArch64 emulation throughput, not shell performance.
- `guest-bench.sh`: distro shell and package-manager workloads.

Do not compare their numbers as if they were the same metric.

## 4. Measure MicroLinux shell overhead

After the standalone shell is integrated into an experimental initramfs,
run at least 10 cold boots and 10 warm boots with the same Unkernel build,
memory size, CPU count, browser, host machine, and workload. Capture:
- browser launch to first shell prompt (ms)
- shell executable size (bytes)
- initramfs size (bytes)
- total WASM bundle size (bytes)
- resident guest memory after prompt (MiB)
- median and p95 command latency for `echo`, `pwd`, `ls`, and `cat`
- exit status and output checksum for every test

Interleave baseline BusyBox and MicroLinux runs (A/B/A/B) to reduce thermal
and background-load bias. Report median and p95, not just the fastest run.
Record raw per-run results in CSV and include the exact commit SHA.

## Current benchmark status

No benchmark has been executed in this environment. This session cannot
resolve GitHub or download the full repository into a local build container,
and no Zig/QEMU toolchain or running Unkernel guest is available here.
Therefore there are no measured size, boot-time, memory, or throughput
numbers to claim yet.
