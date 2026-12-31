PREFIX ?= /usr/local
DESTDIR ?=
CC ?= cc
AR ?= ar
RANLIB ?= ranlib
CFLAGS ?= -O2 -std=c89 -pedantic -Wall -Wextra
CPPFLAGS ?= -Iinclude -Isrc
BUILD_DIR ?= build-make

LIB_SOURCES = \
	src/status.c \
	src/allocator.c \
	src/version.c \
	src/io/byte_array.c \
	src/io/stream.c \
	src/io/bit_input.c \
	src/io/bit_output.c \
	src/io/metrics.c \
	src/util/integer_util.c \
	src/primitives/boolean.c \
	src/primitives/unsigned_integer.c \
	src/primitives/integer.c \
	src/primitives/unary_integer.c \
	src/primitives/elias_gamma.c \
	src/primitives/elias_delta.c \
	src/primitives/elias_omega.c \
	src/primitives/golomb.c \
	src/primitives/gamma_golomb.c \
	src/primitives/rice.c \
	src/primitives/exponential_golomb.c \
	src/primitives/adaptive_rice.c \
	src/primitives/base128_varint.c

LIB_OBJECTS = $(LIB_SOURCES:src/%.c=$(BUILD_DIR)/%.o)

.PHONY: all lib test example tools install clean

all: lib

lib: $(BUILD_DIR)/libdcp.a

$(BUILD_DIR)/libdcp.a: $(LIB_OBJECTS)
	$(AR) rcs $@ $^

$(BUILD_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

test: $(BUILD_DIR)/dcp_tests
	./$(BUILD_DIR)/dcp_tests

$(BUILD_DIR)/dcp_tests: tests/test_main.c $(BUILD_DIR)/libdcp.a
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_main.c $(BUILD_DIR)/libdcp.a -o $@

example: $(BUILD_DIR)/dcp_basic
	./$(BUILD_DIR)/dcp_basic

tools: $(BUILD_DIR)/dcp_coverage_check

$(BUILD_DIR)/dcp_coverage_check: tools/coverage_check.c
	$(CC) $(CFLAGS) tools/coverage_check.c -o $@

$(BUILD_DIR)/dcp_basic: examples/dcp_basic.c $(BUILD_DIR)/libdcp.a
	$(CC) $(CPPFLAGS) $(CFLAGS) examples/dcp_basic.c $(BUILD_DIR)/libdcp.a -o $@

install: lib
	install -d $(DESTDIR)$(PREFIX)/include/dcp/io $(DESTDIR)$(PREFIX)/include/dcp/util \
		$(DESTDIR)$(PREFIX)/include/dcp/primitives $(DESTDIR)$(PREFIX)/lib
	cp -R include/dcp/. $(DESTDIR)$(PREFIX)/include/dcp/
	install -m 644 $(BUILD_DIR)/libdcp.a $(DESTDIR)$(PREFIX)/lib/libdcp.a

clean:
	rm -rf $(BUILD_DIR)
