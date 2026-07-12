HOST?=DEFAULT_HOST
HOSTARCH?=DEFAULT_ARCH

CFLAGS?=-O2 -g
CPPFLAGS?=
LDFLAGS?=
LIBS?=

DESTDIR?=
PREFIX?=/usr/local
EXEC_PREFIX?=$(PREFIX)
BOOTDIR?=$(EXEC_PREFIX)/boot
INCLUDEDIR?=$(PREFIX)/include

#CFLAGS:=$(CFLAGS) -ffreestanding -Wall -Wextra -pedantic
CFLAGS:=$(CFLAGS) -ffreestanding -Wall -Wextra -flto
CPPFLAGS:=$(CPPFLAGS) -D__is_exodus_kernel -Iinclude
LDFLAGS:=$(LDFLAGS)
ASFLAGS=-felf -iarch/$(HOSTARCH)/asm/
LIBS:=$(LIBS) -nostdlib -lk -lgcc

ARCHDIR=arch/$(HOSTARCH)

include $(ARCHDIR)/make.config
include common/make.config

.PHONY: all clean install install-headers install-kernel
.SUFFIXES: .o .c .S .s

all: kernel.img

kernel.bin: $(OBJS) $(ARCHDIR)/linker.ld
	$(CC) -T $(ARCHDIR)/linker.ld -o $@ $(CFLAGS) $(LINK_LIST)
	$(HOST)-strip $@
ifeq ($(ARCH),x86)
	grub-file --is-x86-multiboot $@
endif

kernel.img: kernel.bin
	$(HOST)-objcopy $< -O binary $@

ifeq ($(ARCH),x86)
$(ARCHDIR)/crtbegin.o $(ARCHDIR)/crtend.o:
	OBJ=`$(CC) $(CFLAGS) $(LDFLAGS) -print-file-name=$(@F)` && cp "$$OBJ" $@
endif

.c.o:
	$(CC) -MD -c $< -o $@ -std=gnu11 $(CFLAGS) $(CPPFLAGS)

.S.o:
	$(CC) -MD -c $< -o $@ $(CFLAGS) $(CPPFLAGS)

.s.o:
	nasm $(ASFLAGS) $<
#	$(CC) -MD -x assembler-with-cpp -c $< -o $@ $(CFLAGS) $(CPPFLAGS)

clean:
	rm -f kernel.bin kernel.img
	rm -f $(OBJS) *.o */*.o */*/*.o
	rm -f $(OBJS:.o=.d) *.d */*.d */*/*.d

install: install-headers install-kernel

install-headers:
	mkdir -p $(DESTDIR)$(INCLUDEDIR)
	cp -R --preserve=timestamps include/. $(DESTDIR)$(INCLUDEDIR)/.

install-kernel: kernel.img
	mkdir -p $(DESTDIR)$(BOOTDIR)
	cp kernel.bin $(DESTDIR)$(BOOTDIR)
	cp kernel.img $(DESTDIR)$(BOOTDIR)

-include $(OBJS:.o=.d)
