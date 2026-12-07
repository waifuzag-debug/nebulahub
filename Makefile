# ─────────────────────────────────────────────────────────────
#  NEBULA HUB — OpenOrbis PS4 Makefile
#  Link with ld.lld directly, following the official OpenOrbis
#  SDL2 sample. The Clang FreeBSD driver injects a host PT_INTERP
#  and FreeBSD startup objects, which are not valid for PS4.
# ─────────────────────────────────────────────────────────────
.RECIPEPREFIX := >

TARGET      := x86_64-pc-freebsd12-elf
OO          := $(OO_PS4_TOOLCHAIN)

CXX         := clang++
LD          := ld.lld

CXXFLAGS := \
    -Iinclude \
    --target=$(TARGET) \
    -fPIC \
    -funwind-tables \
    -fno-exceptions \
    -fno-rtti \
    -fuse-init-array \
    -std=c++17 \
    -O2 \
    -D__ORBIS__ \
    -D_DEFAULT_SOURCE \
    -D_BSD_SOURCE \
    -D_POSIX_C_SOURCE=200809L \
    -isysroot $(OO) \
    -isystem $(OO)/include/c++/v1 \
    -isystem $(OO)/include \
    -Isrc

LDFLAGS := \
    -m elf_x86_64 \
    -pie \
    --script $(OO)/link.x \
    --eh-frame-hdr \
    -L$(OO)/lib

LIBS := \
    -lSDL2 \
    -lSDL2_image \
    -lScePad \
    -lSceUserService \
    -lSceSystemService \
    -lSceVideoOut \
    -lpthread \
    -lkernel \
    -lc \
    -lc++

SRCS := \
    src/main.cpp \
    src/db/database.cpp \
    src/net/fetcher.cpp \
    src/input/controller.cpp \
    src/install/installer.cpp \
    src/ui/renderer.cpp \
    src/ui/screens.cpp \
    src/stubs/audio_stub.cpp

OBJS := $(SRCS:.cpp=.o)

.PHONY: all clean

all: eboot.bin
>@echo "NEBULA HUB PS4 EBOOT build completed."

%.o: %.cpp
>$(CXX) $(CXXFLAGS) -c $< -o $@

eboot.elf: $(OBJS)
>$(LD) $(LDFLAGS) $(OBJS) $(LIBS) $(OO)/lib/crt1.o -o $@

eboot.bin: eboot.elf
>$(OO)/bin/linux/create-fself \
>    -in=eboot.elf \
>    --out=eboot.oelf \
>    --eboot=eboot.bin \
>    --paid=0x3800000000000011 \
>    --ptype=fake

clean:
>rm -rf $(OBJS) eboot.elf eboot.oelf eboot.bin
