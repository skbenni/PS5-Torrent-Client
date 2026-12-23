# Copyright (C) 2026 skbenni
#
# Makefile for the PS5 Torrent Downloader payload
# Uses ps5-payload-sdk for cross-compilation
#
# Prerequisites:
#   - ps5-payload-sdk installed (see README.md)
#   - PS5_PAYLOAD_SDK environment variable set

PS5_PAYLOAD_SDK ?= $(CURDIR)/.deps/ps5-payload-sdk
PS5_PORT ?= 9021

# Homebrew's llvm@18 is keg-only, so the SDK wrappers cannot find it in PATH
ifeq ($(shell uname -s),Darwin)
ifeq ($(LLVM_CONFIG),)
LLVM_CONFIG := $(shell brew --prefix llvm@18 2>/dev/null)/bin/llvm-config
endif
export LLVM_CONFIG
endif

ifeq ($(wildcard $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk),)
$(error PS5 payload SDK not found at $(PS5_PAYLOAD_SDK). Run ./setup.sh first or set PS5_PAYLOAD_SDK)
endif

include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

TARGET = PS5TorrentOptimized
VERSION := 0.1.0

BASE_SRCS = src/main.c \
       src/bencode.c \
       src/torrent.c \
       src/net_utils.c \
       src/ui.c \
       src/http_server.c \
       src/storage.c \
       src/http_web.c \
       src/app_log.c

OBJS = $(BASE_SRCS:.c=.o)

INCLUDES = -Iinclude

CFLAGS = -O2 $(INCLUDES) \
         -Wall -Wextra \
         -Wno-missing-braces \
         -Wno-unused-parameter

LDLIBS = -lufs -lSceSystemService -lSceUserService -lSceAppInstUtil

all: $(TARGET).elf

$(TARGET).elf: $(OBJS) Makefile
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDLIBS)
	@echo "=== Build complete: $(TARGET).elf ==="
	@ls -lh $(TARGET).elf

# Deploy to PS5 (requires PS5_HOST; PS5_PORT defaults to 9021)
test: $(TARGET).elf
	@if [ -z "$(PS5_HOST)" ]; then \
		echo "Please set the PS5_HOST environment variable"; \
		exit 1; \
	fi
	@$(PS5_DEPLOY) -h $(PS5_HOST) -p $(PS5_PORT) $(TARGET).elf
	@echo "Payload sent to $(PS5_HOST):$(PS5_PORT)"

clean:
	rm -f $(OBJS) $(TARGET).elf

distclean: clean
	rm -rf *.elf *.o *~

.PHONY: all clean distclean test
