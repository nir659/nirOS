# nirOS

nirOS is a custom x86-64 operating system kernel supporting multitasking, filesystems, and userspace apps.

## Overview

- **Main Features:** Memory management (physical/virtual), cooperative multitasking, VFS with devfs/tarfs, interrupt and driver support, and detailed kernel panic screens.
- **Bootloader:** Uses Limine protocol for UEFI booting.
- **Build Process:** Automated scripts handle source generation, compilation, and linking. Generated files (symbols, initramfs) are kept separate and all outputs go into `build/` (which is gitignored).
- **Key Dependencies:** Requires GCC/Clang (x86-64), NASM, GNU Make, Python, QEMU, and binutils. Some headers and bootloader support are vendored in `third_party/`.

## Quick Start

1. Download dependencies:
   ```
   ./get-deps
   ```
2. Build the kernel:
   ```
   make all
   ```
3. Run in QEMU:
   ```
   make run
   ```
4. Build with debug symbols:
   ```
   make debug
   ```

## Other Information

- Main make targets: `all`, `run`, `debug`, `clean`, `genclean`, `depclean`
- Generated files and third-party code are kept out of version control.
- See individual files for licensing.

## Roadmap

- Networking stack groundwork with an e1000 (or similar) driver plus ARP/ICMP and a minimal UDP layer to drive early `netcat` tests.
- Socket API that mirrors Berkeley sockets so user programs can access networking and IPC consistently once UDP support lands.
- Filesystem upgrades that add block-device abstractions and an additional on-disk format (for example ext2) with optional journaling.
- Process and scheduling enhancements: richer task states, per-process address spaces, and loader improvements for more complex user apps.
- Diagnostics tooling such as structured kernel logs, tracing hooks, and automated QEMU smoke tests to keep regressions in check.
- Developer experience polish: contributor guide updates and local CI scripts that lint, build, and run smoke tests before commits.

For details, consult source files and build scripts.