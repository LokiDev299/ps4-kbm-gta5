TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
CC        := clang++
LD        := ld.lld
CREATE_FSELF := $(TOOLCHAIN)/bin/linux/create-fself

TARGET_ELF := kbm_gta5.elf
TARGET_PRX := kbm_gta5.prx

CFLAGS  := -cc1 -triple x86_64-pc-freebsd12-elf -internal-isystem $(TOOLCHAIN)/include \
           -internal-isystem $(TOOLCHAIN)/include/c++/v1 -std=c++17 -O2 -fPIC -D__ORBIS__
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr \
           -L$(TOOLCHAIN)/lib -lkernel -lc -lc++ -lScePad -lSceUsbd -lSceSysmodule

SRCS := src/main.cpp
OBJS := $(SRCS:.cpp=.o)

all: $(TARGET_PRX)

%.o: %.cpp
	$(CC) $(CFLAGS) -o $@ -c $<

$(TARGET_ELF): $(OBJS)
	$(LD) $(TOOLCHAIN)/lib/crtlib.o $(OBJS) $(LDFLAGS) -o $(TARGET_ELF)

$(TARGET_PRX): $(TARGET_ELF)
	$(CREATE_FSELF) -in=$(TARGET_ELF) -out=$(TARGET_PRX) --lib=$(TARGET_PRX) --paid 0x3800000000000011

clean:
	rm -f $(OBJS) $(TARGET_ELF) $(TARGET_PRX)
