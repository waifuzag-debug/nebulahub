# ─────────────────────────────────────────────────────────────
#  NEBULA HUB — Makefile
#  Uses '>' instead of TAB for recipe lines (.RECIPEPREFIX below) —
#  tabs get silently mangled by mobile clipboards/keyboards, '>' never does.
# ─────────────────────────────────────────────────────────────
.RECIPEPREFIX := >

TARGET      := x86_64-pc-freebsd12-elf
OO          := $(OO_PS4_TOOLCHAIN)
STUBS       := stubs

CXX         := clang++
LD          := clang++

CXXFLAGS := \
    -Iinclude \
    --target=$(TARGET) \
    -fPIC \
    -fno-exceptions \
    -fno-asynchronous-unwind-tables \
    -fno-unwind-tables \
    -fno-rtti \
    -std=c++17 \
    -O2 \
    -D__ORBIS__ \
    -D_DEFAULT_SOURCE \
    -D_BSD_SOURCE \
    -D_POSIX_C_SOURCE=200809L \
    -isysroot $(OO) \
    -isystem $(OO)/include/c++/v1 \
    -isystem $(OO)/include \
    -Isrc \
    -rtlib=compiler-rt \
    --unwindlib=libunwind

LDFLAGS := \
    --target=$(TARGET) \
    -fuse-ld=lld \
    -isysroot $(OO) \
    -B$(STUBS) \
    -L$(STUBS) \
    --unwindlib=libunwind \
    -Wl,--eh-frame-hdr \
    -Wl,-pie \
    -Wl,-z,max-page-size=0x4000 \
    -Wl,-z,relro \
    -Wl,--script=$(OO)/link.x \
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

.PHONY: all clean stubs

all: eboot.bin
>@echo "eboot.bin built — GP4/PKG step handled separately until the real tool syntax is confirmed."

stubs:
>mkdir -p $(STUBS)
>cp $(OO)/lib/crt1.o $(STUBS)/crt1.o
>cp $(OO)/lib/crti.o $(STUBS)/crti.o
>cp $(OO)/lib/crtn.o $(STUBS)/crtn.o
>echo "" | $(CXX) --target=$(TARGET) -isysroot $(OO) -x c++ -c -o $(STUBS)/crtbegin.o -
>echo "" | $(CXX) --target=$(TARGET) -isysroot $(OO) -x c++ -c -o $(STUBS)/crtend.o -
>ar rc $(STUBS)/libgcc.a
>ar rc $(STUBS)/libgcc_s.a

%.o: %.cpp
>$(CXX) $(CXXFLAGS) -c $< -o $@

eboot.elf: stubs $(OBJS)
>$(LD) $(LDFLAGS) $(OBJS) $(LIBS) -o $@

eboot.bin: eboot.elf
>$(OO)/bin/linux/create-fself \
>    -in=eboot.elf \
>    --out=eboot.oelf \
>    --eboot=eboot.bin \
>    --paid=0x3800000000000011 \
>    --ptype=fake

clean:
>rm -rf $(OBJS) eboot.elf eboot.oelf eboot.bin project.gp4 $(STUBS)
