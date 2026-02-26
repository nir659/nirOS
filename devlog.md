# Porting My Neural Network Into `nirOS`: What I Changed and Why

I copied my NN code into the `nirOS` tree so it could be built as part of the kernel, not as a separate CMake project.  
The goal was simple: make it compile and run in a freestanding OS environment with no standard C++ runtime.

## 1. Moved the NN code into the kernel layout

I copied the NN headers and sources into:

- `src/kernel/neural_net/include`
- `src/kernel/neural_net/src`

Why: this keeps the neural network as a first-class kernel module and makes build integration straightforward.

## 2. Taught `GNUmakefile` about C++ kernel sources

I updated source discovery and object/dependency generation to include `.cpp`:

- Added `CPPFILES` discovery
- Added `.cpp` objects to `OBJ`
- Added `.cpp` dependency files to `HEADER_DEPS`

Why: without this, C++ files exist in the tree but never get compiled or linked.

## 3. Added kernel-safe C++ compile rules

I kept a dedicated `.cpp` rule with:

- `-fno-exceptions`
- `-fno-rtti`
- `-fno-use-cxa-atexit`
- `-fno-threadsafe-statics`

Why: kernel mode does not provide the usual C++ runtime support for exceptions, RTTI, static initialization guards, or atexit behavior.

## 4. Added NN include path to preprocessor flags

I added:

- `-I src/kernel/neural_net/include`

Why: NN headers must resolve cleanly from anywhere in the kernel build.

## 5. Handled floating-point safely in build flags

The kernel C flags used `-mgeneral-regs-only`, which blocks floating-point/SSE usage.  
That is fine for most kernel C code, but neural network math uses floats.

So I:

- Added a special `math.c` rule compiled without `-mgeneral-regs-only`
- Ensured C++ NN objects also build without `-mgeneral-regs-only` while preserving arch/kernel flags

Why: avoids compile failures and ensures FP code is generated where needed.

## 6. Added missing freestanding libc/runtime pieces

I added:

- `src/kernel/libc/math.h`
- `src/kernel/libc/math.c`
- `src/kernel/libc/cpp_support.cpp`

Why:

- NN math needed `expf`, `logf`, `sqrtf`, and `powf`
- C++ allocation required `operator new/delete` mapped to kernel `malloc/free`

## 7. Made libc headers C++-compatible

I added `extern "C"` guards to kernel libc headers:

- `stdlib.h`
- `stdio.h`
- `string.h`
- `math.h`

Why: prevents C++ name mangling issues when C and C++ objects link together.

## 8. Updated the NN shim for kernel libc

I changed the NN shim to use kernel headers and allocators:

- kernel `math.h`
- kernel `malloc/free`

Why: the NN layer should depend only on kernel-provided interfaces, not host libc/stdlib.

## 9. Removed `<random>` and replaced RNG

I replaced STL RNG with:

- `xorshift32` for core PRNG
- Box-Muller transform for Gaussian sampling (`logf`/`sqrtf`)

Why: `<random>` is heavyweight and unavailable in this freestanding setup.

## 10. Updated dense layer initialization

I rewired dense layer weight init to use:

- kernel math (`sqrtf`)
- new RNG helpers (`rng_uniform`)

Why: removes `<random>`/`<cmath>` dependency while keeping Xavier-style initialization behavior.

## 11. Rewrote CSV loading without STL

I replaced `std::ifstream`/`std::string` parsing with:

- TarFS-backed file loading
- raw-buffer numeric parsing

Why: no iostreams/strings in kernel mode, and data should come from initramfs/TarFS.

## 12. Added `tarfs_open` / `tarfs_read` API

I introduced explicit TarFS helpers and used them in NN CSV loading.

Why: this gives NN code a direct, predictable way to access embedded files from the kernel filesystem.

## 13. Removed `<vector>` from dataloader and network internals

I replaced STL containers in the remaining NN core with manual kernel-safe storage:

- `dataloader` now uses a raw `size_t* indices` buffer and custom Fisher-Yates shuffle
- `forward_cache` now uses raw `tensor*` arrays
- `network` stages are managed via a growable raw `stage*` buffer
- backprop gradients now use a custom `gradients_list` instead of `std::vector`
- `sgd` was updated to consume `gradients_list`

Why: this was the last major blocker preventing freestanding C++ compilation with `-nostdinc`.

## 14. Fixed interrupt header warning surfaced during build

I added a forward declaration for `struct interrupt_frame` in `interrupts/generic.h`.

Why: this removes the warning about a struct declared only inside a parameter list when `spurious.c` includes that header.

## 15. Wired NN execution into the kernel shell

I added a minimal C++ entrypoint:

- `extern "C" void run_inference()` in `src/kernel/neural_net/src/neural_net_main.cpp`

And exposed it through shell commands:

- `NN`
- `TRAIN` (alias)

Why: this gives a direct way to run NN code from inside nirOS without touching boot flow or scheduler internals.

## 16. Reduced build to prototype-only NN sources

I trimmed the makefile source set so only inference-critical NN files are compiled:

- kept: `tensor`, `dense`, `relu`, `net`, `rng`, `neural_net_main`
- excluded: `csv`, `dataloader`, `loss`, `sgd`, `math_impl`

Why: this keeps the kernel prototype small and focused while still proving end-to-end NN execution in-OS.

## 17. Debugging Struggle: Repeated `NN` Calls Caused Page Faults

After we got the `NN` shell command running, it appeared to work once or twice, then crashed around the third run with a page fault.

The first suspicion was NN memory management, but the real root cause was in kernel `printf`.

What we found:

- `stdio.c` wrote an 81-byte string (80 spaces + null terminator) into an 80-byte terminal row
- this created a one-byte overflow on every print line
- repeated `NN` logs amplified memory corruption until the kernel faulted

Fixes applied:

- replaced unsafe row writes with bounded `memset` + bounded copy
- made `snprintf` copy bounded and safe for small buffers
- simplified NN fixed-point output to avoid format assumptions not supported by this minimal `printf`

Why this matters: this bug was outside NN code but looked like an NN runtime stability issue. It was a good reminder that kernel bring-up bugs often come from shared infrastructure (logging, allocators, string ops), not the feature being tested.

## Current Result

The NN prototype is compiled, linked into `kernel.elf`, and invokable from the shell.  
`make all` succeeds with the freestanding kernel toolchain.

Important: it is command-triggered (`NN`/`TRAIN`), not auto-run at boot.

Current output (example):

- `NN: output[0] = -0.015`
- `NN: output[1] = -0.177`

## How To Run The NN Inside nirOS

The prototype hooks are already wired:

- `run_inference()` exists in C++
- shell command `NN` calls it (`TRAIN` is an alias)
- no external dataset is required for this minimal demo

Then run:

```bash
make run
```

At the kernel shell prompt, type your command (for example `NN` or `TRAIN`) to execute the NN code in-kernel.

## Next Steps Roadmap

1. Re-introduce data path for real inference
- Re-enable `csv` + TarFS dataset loading in prototype mode
- add a tiny model/data file in `src/assets/initramfs/`

2. Add deterministic regression command
- add `NNTEST` that runs fixed input and checks expected output range
- print pass/fail in shell for quick sanity checks after kernel changes

3. Harden kernel libc formatting and safety
- add small unit-style checks for `printf`/`snprintf` edge cases
- audit other fixed-size buffers in terminal and shell paths

4. Restore training pipeline incrementally
- re-enable `loss`, `sgd`, then `dataloader` in separate steps
- validate each step with a dedicated shell command before combining

5. Performance + observability pass
- add lightweight timing around inference
- log allocator pressure during NN execution to catch leaks/regressions early
