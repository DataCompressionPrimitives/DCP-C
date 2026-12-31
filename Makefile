CC ?= cc
AR ?= ar
RANLIB ?= ranlib
CFLAGS ?= -O2 -std=c89 -pedantic -Wall -Wextra
CPPFLAGS ?= -Iinclude
BUILD_DIR ?= build-make

LIB_SOURCES = \
	src/status.c \
	src/allocator.c \
	src/version.c \
	src/io/byte_array.c \
	src/io/stream.c \
	src/io/bit_input.c \
	src/io/bit_output.c \
	src/io/metrics.c

LIB_OBJECTS = $(LIB_SOURCES:src/%.c=$(BUILD_DIR)/%.o)

.PHONY: all lib test example clean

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

$(BUILD_DIR)/dcp_basic: examples/dcp_basic.c $(BUILD_DIR)/libdcp.a
	$(CC) $(CPPFLAGS) $(CFLAGS) examples/dcp_basic.c $(BUILD_DIR)/libdcp.a -o $@

clean:
	rm -rf $(BUILD_DIR)
