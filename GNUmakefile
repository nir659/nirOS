# This file was taken and modified from https://codeberg.org/Limine/limine-c-template/raw/commit/c8bc5a2b93397a19272a19a6004b0eeb1e90d982/kernel/GNUmakefile

CFLAGS := -O2 -g -fno-omit-frame-pointer -DMUTE_KERNEL_PANIC

# Nuke built-in rules.
.SUFFIXES:

# This is the name that our final executable will have.
# Change as needed.
override OUTPUT := kernel.elf

# Target architecture to build for. Default to x86_64.
ARCH := x86_64

# Install prefix; /usr/local is a good, standard default pick.
PREFIX := /usr/local

# Check if the architecture is supported.
ifeq ($(filter $(ARCH),aarch64 loongarch64 riscv64 x86_64),)
    $(error Architecture $(ARCH) not supported)
endif

# User controllable toolchain and toolchain prefix.
TOOLCHAIN :=
TOOLCHAIN_PREFIX :=
ifneq ($(TOOLCHAIN),)
    ifeq ($(TOOLCHAIN_PREFIX),)
        TOOLCHAIN_PREFIX := $(TOOLCHAIN)-
    endif
endif

# User controllable C compiler command.
ifneq ($(TOOLCHAIN_PREFIX),)
    CC := $(TOOLCHAIN_PREFIX)gcc
else
    CC := cc
endif

# User controllable linker command.
LD := $(TOOLCHAIN_PREFIX)ld

# Defaults overrides for variables if using "llvm" as toolchain.
ifeq ($(TOOLCHAIN),llvm)
    CC := clang
    LD := ld.lld
endif

# User controllable C preprocessor flags. We set none by default.
CPPFLAGS :=

ifeq ($(ARCH),x86_64)
    # User controllable nasm flags.
    NASMFLAGS := -g
endif

# User controllable linker flags. We set none by default.
LDFLAGS :=

# Ensure the dependencies have been obtained.
TARGETS := $(if $(MAKECMDGOALS),$(MAKECMDGOALS),all)

ifneq ($(filter-out clean depclean genclean,$(TARGETS)),)
    ifeq ($(wildcard .deps-obtained),)
        $(error Please run the ./get-deps script first)
    endif
endif

# Check if CC is Clang.
override CC_IS_CLANG := $(shell ! $(CC) --version 2>/dev/null | grep -q '^Target: '; echo $$?)

# Internal C flags that should not be changed by the user.
override CFLAGS += \
    -Wall \
    -Wextra \
    -std=gnu11 \
    -DKERNEL_MODE \
    -nostdinc \
    -ffreestanding \
    -fno-stack-protector \
    -fno-stack-check \
    -fno-lto \
    -fno-PIC \
    -ffunction-sections \
    -fdata-sections \
    -mgeneral-regs-only \

override CXXFLAGS = $(filter-out -std=gnu11 -mgeneral-regs-only,$(CFLAGS))

# Internal C preprocessor flags that should not be changed by the user.
override CPPFLAGS := \
    -I src \
    -I src/kernel/neural_net/include \
    -I build/generated \
    -I third_party/limine-protocol/include \
    -isystem third_party/freestnd-c-hdrs/include \
    $(CPPFLAGS) \
    -DLIMINE_API_REVISION=3 \
    -MMD \
    -MP

ifeq ($(ARCH),x86_64)
    # Internal nasm flags that should not be changed by the user.
    override NASMFLAGS := \
        $(patsubst -g,-g -F dwarf,$(NASMFLAGS)) \
        -Wall
endif

# Architecture specific internal flags.
ifeq ($(ARCH),x86_64)
    ifeq ($(CC_IS_CLANG),1)
        override CC += \
            -target x86_64-unknown-none-elf
    endif
    override CFLAGS += \
        -m64 \
        -march=x86-64 \
        -mabi=sysv \
        -mno-red-zone \
        -mcmodel=kernel
    override LDFLAGS += \
        -m elf_x86_64
    override NASMFLAGS := \
        -f elf64 \
        $(NASMFLAGS)
endif
ifeq ($(ARCH),aarch64)
    ifeq ($(CC_IS_CLANG),1)
        override CC += \
            -target aarch64-unknown-none-elf
    endif
    override CFLAGS += \
        -mcpu=generic \
        -march=armv8-a+nofp+nosimd \
        -mgeneral-regs-only
    override LDFLAGS += \
        -m aarch64elf
endif
ifeq ($(ARCH),riscv64)
    ifeq ($(CC_IS_CLANG),1)
        override CC += \
            -target riscv64-unknown-none-elf
        override CFLAGS += \
            -march=rv64imac
    else
        override CFLAGS += \
            -march=rv64imac_zicsr_zifencei
    endif
    override CFLAGS += \
        -mabi=lp64 \
        -mno-relax
    override LDFLAGS += \
        -m elf64lriscv \
        --no-relax
endif
ifeq ($(ARCH),loongarch64)
    ifeq ($(CC_IS_CLANG),1)
        override CC += \
            -target loongarch64-unknown-none-elf
    endif
    override CFLAGS += \
        -march=loongarch64 \
        -mabi=lp64s \
        -mfpu=none \
        -msimd=none
    override LDFLAGS += \
        -m elf64loongarch
endif

# Internal linker flags that should not be changed by the user.
override LDFLAGS += \
    -nostdlib \
    -static \
    -z max-page-size=0x1000 \
    --gc-sections \
    -T scripts/$(ARCH).lds

override SRCFILES := $(shell find -L src third_party/cc-runtime/src -type f -not -path 'src/arch/*' -not -path 'src/user/*' -not -path 'src/assets/*' 2>/dev/null | LC_ALL=C sort)
# Add generated files if they exist
override SRCFILES += $(shell find -L build/generated -name "*.c" -type f 2>/dev/null | LC_ALL=C sort)
# Add architecture specific files, if they exist.
override SRCFILES += $(shell find -L src/arch/$(ARCH) -type f 2>/dev/null | LC_ALL=C sort)
# Prototype build: keep only NN inference core sources in-kernel.
override SRCFILES := $(filter-out \
    src/kernel/neural_net/src/csv.cpp \
    src/kernel/neural_net/src/dataloader.cpp \
    src/kernel/neural_net/src/loss.cpp \
    src/kernel/neural_net/src/math_impl.cpp \
    src/kernel/neural_net/src/sgd.cpp, \
    $(SRCFILES))
# Obtain the object and header dependencies file names.
override CFILES := $(filter %.c,$(SRCFILES))
override CPPFILES := $(filter %.cpp,$(SRCFILES))
override ASFILES := $(filter %.S,$(SRCFILES))
ifeq ($(ARCH),x86_64)
override NASMFILES := $(filter %.asm,$(SRCFILES))
endif
# Transform paths: strip 'build/' prefix from generated files for object paths
override OBJ_CFILES := $(CFILES)
override OBJ_CFILES := $(patsubst build/%,%,$(OBJ_CFILES))
override OBJ_CPPFILES := $(CPPFILES)
override OBJ_CPPFILES := $(patsubst build/%,%,$(OBJ_CPPFILES))
override OBJ := $(addprefix build/obj/$(ARCH)/,$(OBJ_CFILES:.c=.c.o) $(OBJ_CPPFILES:.cpp=.cpp.o) $(ASFILES:.S=.S.o))
ifeq ($(ARCH),x86_64)
override OBJ_NASMFILES := $(NASMFILES)
override OBJ_NASMFILES := $(patsubst build/%,%,$(OBJ_NASMFILES))
override OBJ += $(addprefix build/obj/$(ARCH)/,$(OBJ_NASMFILES:.asm=.asm.o))
endif
override HEADER_DEPS := $(addprefix build/obj/$(ARCH)/,$(OBJ_CFILES:.c=.c.d) $(OBJ_CPPFILES:.cpp=.cpp.d) $(ASFILES:.S=.S.d))

.PHONY: run
run:
	make clean
	./scripts/gen-all.sh
	make all -j${nproc}
	cp ./build/bin/$(ARCH)/kernel.elf ./kernel.elf
	mkdir -p ./EFI/BOOT
	cp ./build/artifacts/EFI/BOOT/BOOTX64.EFI ./EFI/BOOT/BOOTX64.EFI
	cp ./build/initramfs.tar ./initramfs.tar 2>/dev/null || true
	qemu-system-x86_64 \
		-machine q35,accel=kvm \
		-cpu host \
		-m 512M \
		-drive if=pflash,format=raw,readonly=on,file=./build/artifacts/OVMF_CODE.4m.fd \
		-drive if=pflash,format=raw,readonly=on,file=./build/artifacts/OVMF_VARS.4m.fd \
		-drive format=raw,file=fat:rw:. \
		-boot d \
		-audiodev pa,id=speaker -machine pcspk-audiodev=speaker


.PHONY: all
all: build/bin/$(ARCH)/$(OUTPUT)

# Include header dependencies.
-include $(HEADER_DEPS)

# Link rules for the final executable.
build/bin/$(ARCH)/$(OUTPUT): GNUmakefile scripts/$(ARCH).lds $(OBJ)
	mkdir -p "$(dir $@)"
	$(LD) $(LDFLAGS) $(OBJ) -o $@

# Compilation rules for *.c files.
build/obj/$(ARCH)/%.c.o: %.c GNUmakefile
	mkdir -p "$(dir $@)"
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

# Math intrinsics use floating-point operations, so they cannot use -mgeneral-regs-only.
build/obj/$(ARCH)/src/kernel/libc/math.c.o: src/kernel/libc/math.c GNUmakefile
	mkdir -p "$(dir $@)"
	$(CC) $(filter-out -mgeneral-regs-only,$(CFLAGS)) $(CPPFLAGS) -c $< -o $@

# Special rule for generated files in build/generated/
build/obj/$(ARCH)/generated/%.c.o: build/generated/%.c GNUmakefile
	mkdir -p "$(dir $@)"
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

# Compilation rules for *.S files.
build/obj/$(ARCH)/%.S.o: %.S GNUmakefile
	mkdir -p "$(dir $@)"
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

# Compilation rules for *.cpp files.
build/obj/$(ARCH)/%.cpp.o: %.cpp GNUmakefile
	mkdir -p "$(dir $@)"
	# -fno-exceptions: We don't have unwinding support
	# -fno-rtti: We don't have type info support
	$(CC) $(CXXFLAGS) $(CPPFLAGS) -std=gnu++23 -fno-exceptions -fno-rtti -fno-use-cxa-atexit -fno-threadsafe-statics -c $< -o $@

ifeq ($(ARCH),x86_64)
# Compilation rules for *.asm (nasm) files.
build/obj/$(ARCH)/%.asm.o: %.asm GNUmakefile
	mkdir -p "$(dir $@)"
	nasm $(NASMFLAGS) $< -o $@
endif

# Remove object files and the final executable.
.PHONY: clean
clean:
	rm -rf ./build/bin
	rm -rf ./build/obj
	rm -rf ./build/kernel.elf
	rm -f ./kernel.elf
	rm -rf ./EFI
	rm -f ./initramfs.tar

.PHONY: genclean
genclean:
	rm -rf ./build/generated/*.c
	rm -rf ./build/generated/*.hash
	rm -rf ./build/*.tar

# Remove downloaded dependencies.
.PHONY: depclean
depclean:
	rm -rf .deps-obtained third_party/freestnd-c-hdrs third_party/cc-runtime third_party/limine-protocol

.PHONY: debug
debug:
	make clean
	make genclean
	./scripts/gen-all.sh
	make all -j${nproc}
	cp ./build/bin/$(ARCH)/kernel.elf ./build/kernel.elf
	cp ./build/bin/$(ARCH)/kernel.elf ./kernel.elf
	./scripts/gen-symbols.py
	make clean
	make all -j${nproc}
	cp ./build/bin/$(ARCH)/kernel.elf ./kernel.elf
	mkdir -p ./EFI/BOOT
	cp ./build/artifacts/EFI/BOOT/BOOTX64.EFI ./EFI/BOOT/BOOTX64.EFI
	cp ./build/initramfs.tar ./initramfs.tar 2>/dev/null || true
	qemu-system-x86_64 \
		-machine q35,accel=kvm \
		-cpu host \
		-m 512M \
		-drive if=pflash,format=raw,readonly=on,file=./build/artifacts/OVMF_CODE.4m.fd \
		-drive if=pflash,format=raw,readonly=on,file=./build/artifacts/OVMF_VARS.4m.fd \
		-drive format=raw,file=fat:rw:. \
		-boot d \
		-audiodev pa,id=speaker -machine pcspk-audiodev=speaker
