# Isletim Sistemleri 2026 Donem Projesi - Makefile
# Kullanim: make | make run CONFIG=configs/example.conf | make clean
CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L -pthread -g -Isrc -Isrc/common
LDFLAGS = -pthread
TARGET  = bin/ossim
SRCS    = $(wildcard src/*.c) $(wildcard src/common/*.c)
OBJS    = $(SRCS:src/%.c=build/%.o)
CONFIG ?= configs/example.conf

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p bin
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

build/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET) $(CONFIG)

clean:
	rm -rf build bin

.PHONY: all run clean
