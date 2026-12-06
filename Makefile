TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
CC        := clang++
LD        := ld.lld

TARGET_PRX := kbm_to_pad.prx
OBJS       := src/prx_main.o src/mapper.o

CFLAGS := -cc1 -triple x86_64-pc-freebsd12-elf \
          -internal-isystem $(TOOLCHAIN)/include \
          -internal-isystem $(TOOLCHAIN)/include/c++/v1 \
          -std=c++17 -O2 -fPIC -D__ORBIS__

LDFLAGS := -m elf_x86_64 -shared --script $(TOOLCHAIN)/link.x \
           --eh-frame-hdr -L$(TOOLCHAIN)/lib \
           -lkernel -lc -lc++ -lScePad -lSceUsbd -lSceSysmodule

all: $(TARGET_PRX)

%.o: %.cpp
	$(CC)$(CFLAGS) -o $@ -c$<

$(TARGET_PRX): $(OBJS)$(LD) $(TOOLCHAIN)/lib/crtlib.o $(OBJS) $(LDFLAGS) -o$(TARGET_PRX)

clean:
	rm -f $(OBJS)$(TARGET_PRX)
