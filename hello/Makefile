CFLAGS?=-O2 -g
CPPFLAGS?=
LDFLAGS?=
LIBS?=

DESTDIR?=
PREFIX?=/usr/local
EXEC_PREFIX?=$(PREFIX)
BINDIR?=$(EXEC_PREFIX)/bin

#CFLAGS:=$(CFLAGS) -fPIE -Wall -Wextra -Wl,-Ttext-segment,0x118EEA
#CFLAGS:=$(CFLAGS) -Wall -Wextra -Wl,--oformat=binary
CFLAGS:=$(CFLAGS) -Wall -Wextra -fno-pic -fno-pie -ffreestanding
CPPFLAGS:=$(CPPFLAGS)
LIBS:=$(LIBS) -nostdlib -lc

all: hello

.PHONY: all clean install

hello.o: hello.c
	$(CC) -c $< -o $@ -std=gnu11 $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) $(LIBS)
#	$(CC) $< -o $@ -std=gnu11 $(CFLAGS) $(CPPFLAGS) $(LDFLAGS)
#	$(HOST)-strip --strip-all $@
#	$(HOST)-objdump -fd $@ | grep 'start address'

#hello: hello.o
#	$(HOST)-objcopy -O binary -j .text $< $@

hello1.o: hello1.c
	$(CC) -m32 -ffreestanding -c $< -o $@ -fno-pic -fno-pie

clean:
	rm -f hello
	rm -f hello.o
	rm -f hello1.o

install: hello.o hello1.o
	mkdir -p $(DESTDIR)$(BINDIR)
#	cp hello $(DESTDIR)$(BINDIR)
	cp hello.o $(DESTDIR)$(BINDIR)
	cp hello1.o $(DESTDIR)$(BINDIR)
