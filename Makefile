include config/make.config

HOSTARCH!=if echo $(HOST) | grep -Eq 'i[[:digit:]]86-'; then \
	  echo i386; \
	else \
	  echo "$(HOST)" | grep -Eo '^[[:alnum:]_]*'; \
	fi

MAKE?=make
AR=$(HOST)-ar
AS=$(HOST)-as
CC=$(HOST)-gcc

PREFIX=/usr
EXEC_PREFIX=$(PREFIX)
BOOTDIR=/boot
LIBDIR=$(EXEC_PREFIX)/lib
INCLUDEDIR=$(PREFIX)/include

# Configure the cross-compiler to use the desired system root.
SYSROOT=$(shell pwd)/sysroot
CC:=$(CC) --sysroot=$(SYSROOT)

## Work around that the -elf gcc targets doesn't have a system include directory
## because it was configured with --without-headers rather than --with-sysroot.
#if echo "$HOST" | grep -Eq -- '-elf($|-)'; then
#  export CC="$CC -isystem=$INCLUDEDIR"
#ifeq ($(shell echo $(HOST) | grep -Eo -- '-elf($$|-)'),-elf)
  CC:=$(CC) -isystem=$(INCLUDEDIR)
#endif
#fi

## Work around that the -elf gcc targets doesn't link in crti.o and crtn.o.
##if echo "$HOST" | grep -Eq -- '-elf($|-)'; then
#ifeq ($(shell echo $(HOST) | grep -Eo -- '-elf($$|-)'),-elf)
#  export CPPFLAGS="$CPPFLAGS -D__HAS_NO_CRT_INIT"
#endif
##fi

export

.PHONY: all clean headers build reset

all: build

headers:
	mkdir -p $(SYSROOT)
	for PROJECT in $(SYSTEM_HEADER_PROJECTS); do \
	  DESTDIR="$(SYSROOT)" $(MAKE) -C $${PROJECT} install-headers; \
	done

build: headers
	for PROJECT in $(PROJECTS); do \
	  DESTDIR="$(SYSROOT)" $(MAKE) -C $${PROJECT} install; \
	done

include config/$(ARCH)/make-$(PLATFORM).targets

clean:
	for PROJECT in $(PROJECTS); do \
	  $(MAKE) -C $${PROJECT} clean; \
	done
	-rm -rf sysroot
	-@rm -rf isodir
	-@rm -rf exodus.iso

reset:
	find . -type d -exec chmod 0755 {} \;
	find . -type f -exec chmod 0644 {} \;
