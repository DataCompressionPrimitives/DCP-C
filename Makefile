PREFIX ?= /usr/local
DESTDIR ?=
CC ?= cc
AR ?= ar
CFLAGS ?= -O2 -std=c89 -pedantic -Wall -Wextra
CPPFLAGS ?= -Iinclude -Isrc
BUILD_DIR ?= build-make

LIB_SOURCES = $(sort $(wildcard src/*.c src/*/*.c src/*/*/*.c))

LIB_OBJECTS = $(LIB_SOURCES:src/%.c=$(BUILD_DIR)/%.o)

.PHONY: all lib test example tools install clean

all: lib

lib: $(BUILD_DIR)/libdcp.a

$(BUILD_DIR)/libdcp.a: $(LIB_OBJECTS)
	$(AR) rcs $@ $^

$(BUILD_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

test: $(BUILD_DIR)/dcptests
	./$(BUILD_DIR)/dcptests

$(BUILD_DIR)/dcptests: tests/main.c $(BUILD_DIR)/libdcp.a
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/main.c $(BUILD_DIR)/libdcp.a -o $@

example: $(BUILD_DIR)/dcpbasic
	./$(BUILD_DIR)/dcpbasic

tools: $(BUILD_DIR)/covcheck

$(BUILD_DIR)/covcheck: tools/covcheck.c
	$(CC) $(CFLAGS) tools/covcheck.c -o $@

$(BUILD_DIR)/dcpbasic: examples/basic.c $(BUILD_DIR)/libdcp.a
	$(CC) $(CPPFLAGS) $(CFLAGS) examples/basic.c $(BUILD_DIR)/libdcp.a -o $@

install: lib
	install -d $(DESTDIR)$(PREFIX)/include $(DESTDIR)$(PREFIX)/lib
	cp -R include/dcp $(DESTDIR)$(PREFIX)/include/
	install -m 644 $(BUILD_DIR)/libdcp.a $(DESTDIR)$(PREFIX)/lib/libdcp.a

clean:
	rm -rf $(BUILD_DIR)
