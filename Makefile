
# İşletim Sistemleri 2026 Dönem Projesi - Makefile
# Kullanım:
#   make                          derle (bin/ossim)
#   make run CONFIG=configs/ornek.conf
#   make experiments              5 deneyi çalıştırır (her biri 60 sn), logs/ altına yazar
#   make tsan                     ThreadSanitizer ile derler (yarış durumu kontrolü)
#   make clean
CC      = gcc
EXTRA   =
CFLAGS  = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L -pthread -O2 -g -Isrc -Isrc/common $(EXTRA)
LDFLAGS = -pthread $(EXTRA)
TARGET  = bin/ossim
SRCS    = $(wildcard src/*.c) $(wildcard src/common/*.c)
OBJS    = $(SRCS:src/%.c=build/%.o)
CONFIG ?= configs/ornek.conf
 
all: $(TARGET)
 
$(TARGET): $(OBJS)
	@mkdir -p bin
	$(CC) $(OBJS) -o $@ $(LDFLAGS)
 
build/%.o: src/%.c $(wildcard src/*.h) $(wildcard src/common/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
 
run: $(TARGET)
	./$(TARGET) $(CONFIG)
 
experiments: $(TARGET)
	bash scripts/run_experiments.sh
 
tsan:
	$(MAKE) clean
	$(MAKE) EXTRA=-fsanitize=thread
 
clean:
	rm -rf build bin
 
.PHONY: all run experiments tsan clean
 