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

I trimmed the makefile source set so only inference-critical NN files are compiled, while keeping the CSV data path for Phase 2:

- kept: `tensor`, `dense`, `relu`, `net`, `rng`, `csv`, `neural_net_main`
- excluded: `dataloader`, `loss`, `sgd`, `math_impl`

Why: this keeps the prototype small while enabling an end-to-end file -> parser -> tensor -> inference path in-kernel.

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

## 18. Phase 2 Prep Hooks Added

To prepare for real data/model integration, I added lightweight shell tooling:

- `NNSTRESS`  
  runs quiet inference 20 times and prints heap stats before/after
- `HEAP`  
  prints heap summary + free-list dump
- `TARFLOAT`  
  reads `/nn_probe.txt` from TarFS and parses a single numeric value

I also added:

- heap stat APIs (`heap_total_free`, `heap_largest_free`, `heap_capacity`)
- `run_inference_quiet()` to stress inference without spamming logs
- `src/assets/initramfs/nn_probe.txt` as a data-pipeline probe file

Why: this gives fast signal for leaks, fragmentation symptoms, and TarFS/parser correctness before enabling full CSV/model paths.

## 19. Early Validation Findings

Initramfs pathing:

- `nn_probe.txt` is packed at tar root (`./nn_probe.txt`) as expected

Heap behavior:

- allocator already does adjacent-block coalescing in `kfree`
- heap growth path (`heap_expand_pages`) is active and merges new regions into free list when contiguous

TarFS hardening:

- added path-length guard in `tarfs_open` path construction to avoid stack overflow risk
- `TARFLOAT` allocates `size + 1` and null-terminates after `tarfs_read` for safe text parsing
- added `extern "C"` guards in `tarfs.h` so C++ NN code links correctly to C TarFS symbols (`tarfs_open`, `tarfs_read`)

CSV inference path:

- added `src/assets/initramfs/nn_input.csv` and confirmed it is packaged at tar root
- `run_inference()` now loads `/nn_input.csv` through `load_csv(...)`
- normalization (`value / 255.0f`) is applied on parse to keep memory usage low
- fallback input is still used if the CSV file is missing/invalid

Stress checks:

- repeated `NN` and `NNSTRESS` runs no longer trigger the earlier page fault
- heap snapshots before/after stress runs remain stable with a single merged free block

Math approximation caveat:

- `logf`/`sqrtf` are accurate enough for current prototype usage
- `expf` has significant error for large-magnitude negative inputs due to simple truncated Taylor expansion
- this is acceptable for current minimal demo, but should be improved before complex activations/softmax-heavy workloads

## Current Result

The NN prototype is compiled, linked into `kernel.elf`, and invokable from the shell.  
`make all` succeeds with the freestanding kernel toolchain.

Important: it is command-triggered (`NN`/`TRAIN`), not auto-run at boot.
Important: inference now prefers `/nn_input.csv` from initramfs (first row), with a hardcoded fallback if parsing fails.
Important: row selection and regression testing are now available through shell commands (`NNROW <n>`, `NNTEST`).

Current output (example):

- `NN: output[0] = -0.015`
- `NN: output[1] = -0.177`

## 20. Added `NNROW` And `NNTEST` Commands

I implemented the next Phase 2 command-level validation features:

- `NNROW <row_index>`
  - loads `/nn_input.csv`
  - runs inference on the selected row
  - if the requested row is out-of-range, it logs that and uses row 0
- `NNTEST`
  - runs deterministic inference on row 0
  - checks output ranges:
    - output[0] in `[-0.030, 0.000]`
    - output[1] in `[-0.220, -0.130]`
  - prints `PASS`/`FAIL`

Why: this gives us a reproducible in-kernel regression signal after each kernel change and a simple way to validate multi-row CSV behavior without reintroducing the full training stack.

## 21. Multi-Row Fixture And Validation Sweep

I implemented the next validation layer for row-selection testing.

Fixture update:

- `src/assets/initramfs/nn_input.csv` now has 8 deterministic rows (4 columns each)
- row `0` remains `51,0,204,102` to preserve the established `NNTEST` baseline
- added edge/mixed rows (`0` values, `255` values, and mixed patterns)

Validation command:

- added shell command `NNSUITE`
- it runs:
  - heap stats before
  - `NNROW 0..7`
  - out-of-range probe (`row 999`, expected fallback-to-row-0 behavior)
  - `NNTEST` regression check
  - `20x` quiet inference stress
  - heap stats after

Why: this gives one repeatable command for CSV row coverage, fallback behavior, regression checking, and memory sanity in a single pass.

## How To Run The NN Inside nirOS

The prototype hooks are already wired:

- `run_inference()` exists in C++
- shell command `NN` calls it (`TRAIN` is an alias)
- input file `src/assets/initramfs/nn_input.csv` is embedded into `initramfs.tar`

Then run:

```bash
make run
```

At the kernel shell prompt, type your command (for example `NN` or `TRAIN`) to execute the NN code in-kernel.

Useful commands:

- `NN`
- `NNROW <index>`
- `NNTEST`
- `NNSTRESS`
- `NNSUITE`

## Next Steps Roadmap

1. Capture and freeze baseline output table
- record `output[0]`/`output[1]` from `NNROW 0..7` after a clean boot
- store those values here as a regression matrix

2. Tighten regression checks
- add one additional deterministic constraint for row-level output drift tolerance
- keep `NNTEST` failing when CSV is missing/invalid (already enforced by `source = csv` requirement)

3. Harden kernel libc formatting and safety
- add small unit-style checks for `printf`/`snprintf` edge cases
- audit other fixed-size buffers in terminal and shell paths

4. Restore training pipeline incrementally
- re-enable `loss`, `sgd`, then `dataloader` in separate steps
- validate each step with a dedicated shell command before combining

5. Performance + observability pass
- add lightweight timing around inference
- log allocator pressure during NN execution to catch leaks/regressions early
