PKG_CONFIG ?= pkg-config
CC         ?= gcc

GTK_CFLAGS := $(shell $(PKG_CONFIG) --cflags gtk+-2.0)
GTK_LIBS   := $(shell $(PKG_CONFIG) --libs gtk+-2.0)

VERSION    := 1.0.0
PREFIX     ?= /usr/local

WARN       := -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations
CFLAGS     ?= -O2 -g
CFLAGS     += -std=gnu99 $(WARN) -fPIC -Iinclude $(GTK_CFLAGS)
LDLIBS     := $(GTK_LIBS) -lm

SRC        := $(sort $(wildcard src/*.c))
OBJ        := $(patsubst src/%.c,build/%.o,$(SRC))
HEADERS    := $(wildcard include/m3/*.h) $(wildcard src/*.h)

STATIC     := build/libm3gtk2.a
SHARED     := build/libm3gtk2.so.$(VERSION)
DEMO       := build/m3-demo

all: $(STATIC) $(SHARED) $(DEMO)

build:
	@mkdir -p build

build/%.o: src/%.c $(HEADERS) | build
	$(CC) $(CFLAGS) -c $< -o $@

$(STATIC): $(OBJ)
	ar rcs $@ $^

$(SHARED): $(OBJ)
	$(CC) -shared -Wl,-soname,libm3gtk2.so.1 -o $@ $^ $(LDLIBS)
	ln -sf libm3gtk2.so.$(VERSION) build/libm3gtk2.so.1
	ln -sf libm3gtk2.so.1 build/libm3gtk2.so

$(DEMO): demo/m3-demo.c $(STATIC)
	$(CC) $(CFLAGS) -o $@ demo/m3-demo.c $(STATIC) $(LDLIBS)

build/m3gtk2.pc: Makefile
	@mkdir -p build
	@printf 'prefix=%s\nexec_prefix=$${prefix}\nlibdir=$${exec_prefix}/lib\nincludedir=$${prefix}/include\n\nName: m3gtk2\nDescription: Material 3 widget library for GTK+ 2\nVersion: %s\nRequires: gtk+-2.0\nLibs: -L$${libdir} -lm3gtk2 -lm\nCflags: -I$${includedir}\n' '$(PREFIX)' '$(VERSION)' > $@

install: all build/m3gtk2.pc
	install -d $(DESTDIR)$(PREFIX)/include/m3 $(DESTDIR)$(PREFIX)/lib/pkgconfig
	install -m 644 include/m3/*.h $(DESTDIR)$(PREFIX)/include/m3/
	install -m 644 $(STATIC) $(DESTDIR)$(PREFIX)/lib/
	install -m 755 $(SHARED) $(DESTDIR)$(PREFIX)/lib/
	ln -sf libm3gtk2.so.$(VERSION) $(DESTDIR)$(PREFIX)/lib/libm3gtk2.so
	ln -sf libm3gtk2.so.$(VERSION) $(DESTDIR)$(PREFIX)/lib/libm3gtk2.so.1
	install -m 644 build/m3gtk2.pc $(DESTDIR)$(PREFIX)/lib/pkgconfig/

clean:
	rm -rf build/*.o build/*.a build/*.so* build/m3-demo

.PHONY: all clean install
