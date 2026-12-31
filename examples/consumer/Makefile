PREFIX ?= /usr/local
CC ?= cc
CFLAGS ?= -O2 -std=c89 -pedantic -Wall -Wextra
CPPFLAGS ?= -I$(PREFIX)/include
LDFLAGS ?= -L$(PREFIX)/lib
LDLIBS ?= -ldcp

.PHONY: all clean

all: consumer

consumer: consumer.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LDFLAGS) $(LDLIBS) -o $@

clean:
	rm -f consumer
