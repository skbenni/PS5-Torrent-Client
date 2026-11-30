# Copyright (C) 2026 skbenni
#
# Makefile for the PS5 Torrent Downloader payload
# Uses ps5-payload-sdk for cross-compilation
#
# Prerequisites:
#   - ps5-payload-sdk installed (see README.md)
#   - PS5_PAYLOAD_SDK environment variable set

PS5_PAYLOAD_SDK ?= $(CURDIR)/.deps/ps5-payload-sdk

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
       src/http_web.c

OBJS = $(BASE_SRCS:.c=.o)

INCLUDES = -Iinclude

CFLAGS = -O2 \
         -Wall -Wextra \
         -Wno-missing-braces \
         -Wno-unused-parameter

LDLIBS = -lufs -lSceSystemService -lSceAppInstUtil

all: $(TARGET).elf

$(TARGET).elf: $(OBJS) Makefile
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $(OBJS) $(LDLIBS)
	@echo "=== Build complete: $(TARGET).elf ==="
	@ls -lh $(TARGET).elf

# Deploy to PS5 (requires PS5_HOST and PS5_PORT env vars)
test: $(TARGET).elf
	@if [ -z "$(PS5_HOST)" ] || [ -z "$(PS5_PORT)" ]; then \
		echo "Please set PS5_HOST and PS5_PORT environment variables"; \
		exit 1; \
	fi
	@$(PS5_DEPLOY) -h $(PS5_HOST) -p $(PS5_PORT) $(TARGET).elf
	@echo "Payload sent to $(PS5_HOST):$(PS5_PORT)"

clean:
	rm -f $(OBJS) $(TARGET).elf

distclean: clean
	rm -rf *.elf *.o *~

.PHONY: all clean distclean test
