# Simple Makefile for the pid project

CC ?= gcc
TARGET ?= pid
PREFIX ?= /usr/local
BUILD_DIR ?= build

SRCS := $(wildcard src/*.c src/lib/*.c)
OBJS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRCS))

CFLAGS += -Wall -Wextra -std=gnu11
LDFLAGS ?=

ifdef DEBUG
CFLAGS += -g -O0 -DDEBUG
else
CFLAGS += -O2
endif

all: $(BUILD_DIR)/$(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	$(RM) -rf $(BUILD_DIR)

distclean: clean

install: $(BUILD_DIR)/$(TARGET)
	install -d $(PREFIX)/bin
	install -m 0755 $(BUILD_DIR)/$(TARGET) $(PREFIX)/bin/$(TARGET)

uninstall:
	rm -f $(PREFIX)/bin/$(TARGET)

.PHONY: all clean distclean install uninstall
