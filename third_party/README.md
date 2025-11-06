# Third-Party Dependencies

This directory contains vendored dependencies for nirOS. These are external libraries and headers required for kernel compilation.

## Contents

### cc-runtime/
**Description**: Compiler runtime support library  
**Purpose**: Provides compiler built-in functions required for freestanding environment  
**License**: See `cc-runtime/LICENSE.TXT`  
**Source**: GCC/Clang runtime library components

### freestnd-c-hdrs/
**Description**: Freestanding C standard library headers  
**Purpose**: Provides standard C type definitions (stdint.h, stddef.h, etc.) for freestanding environment  
**License**: See `freestnd-c-hdrs/LICENSE`  
**Headers Included**:
- `stdint.h` - Integer types
- `stddef.h` - Standard definitions (size_t, NULL, etc.)
- `stdbool.h` - Boolean type
- `stdarg.h` - Variable argument lists
- `float.h` - Floating point limits
- `limits.h` - Implementation limits
- `iso646.h` - Alternative operators
- `stdalign.h` - Alignment support
- `stdnoreturn.h` - No-return function attribute

### limine-protocol/
**Description**: Limine bootloader protocol headers  
**Purpose**: Defines the interface between the kernel and Limine bootloader  
**License**: See `limine-protocol/LICENSE`  
**Documentation**: See `limine-protocol/PROTOCOL.md` and `limine-protocol/README.md`  
**Main Header**: `limine-protocol/include/limine.h`

## Updating Dependencies

To update or re-download these dependencies:

```bash
make depclean  # Remove existing dependencies
./get-deps     # Download fresh copies
```

## Build System Integration

These dependencies are integrated into the build system via the GNUmakefile:

- **Include Paths**:
  - `-I third_party/limine-protocol/include` - For `<limine.h>`
  - `-isystem third_party/freestnd-c-hdrs/include` - For standard headers (as system includes)

- **Source Files**:
  - `third_party/cc-runtime/src/` - Compiled and linked with the kernel

## License Information

Each dependency has its own license. Please refer to the respective LICENSE files:
- `cc-runtime/LICENSE.TXT`
- `freestnd-c-hdrs/LICENSE`
- `limine-protocol/LICENSE`

**Important**: When distributing nirOS, ensure compliance with all third-party licenses.

## Notes

- These dependencies are gitignored and must be downloaded using `./get-deps`
- The `.deps-obtained` marker file in the project root indicates successful download
- Do not modify these files directly; they are maintained by their upstream projects

