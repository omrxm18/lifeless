# lifeless - Makefile
# Copyright (c) 2026 omrxm18 <omrxm18@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later

BINARY_NAME = lifeless
SRC_DIR     = src
OUT_DIR     = out
DEBUG_DIR   = debug
OBJ_DIR     = $(OUT_DIR)/obj

CC    ?= cc
STRIP ?= strip

SRCS := \
	$(SRC_DIR)/arena.c \
	$(SRC_DIR)/triage.c \
	$(SRC_DIR)/brain.c \
	$(SRC_DIR)/parser.c \
	$(SRC_DIR)/complaints.c \
	$(SRC_DIR)/life_support.c \
	$(SRC_DIR)/main.c

OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))


DEPS := $(sort $(OBJS:.o=.d))

NPROC ?= $(shell nproc 2>/dev/null || echo 1)

override CPPFLAGS += -I $(SRC_DIR)/include
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
override CFLAGS += -MMD -MP

LDFLAGS ?=
LDLIBS  ?=

find-cc = $(shell command -v $(1)-gcc 2>/dev/null)

.PHONY: native debug help format x86_64 aarch64

help:
	@echo "lifeless, a lifeless language"
	@echo ""
	@echo "targets:"
	@echo "  native            build with host cc for the current device"
	@echo "  debug             build a debug build with host cc"
	@echo "  x86_64            cross build for x86_64-linux-musl"
	@echo "  aarch64           cross build for aarch64-linux-musl"
	@echo "  format            format source files with clang-format"
	@echo ""
	@echo "variables: CC, CFLAGS, CPPFLAGS, LDFLAGS"

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(OUT_DIR)/$(BINARY_NAME): $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) $^ $(LDFLAGS) $(LDLIBS) -o $@

native: $(OUT_DIR)/$(BINARY_NAME)

debug:
	@$(MAKE) CFLAGS="-std=c11 -O2 -g -Wall -Wextra -Wpedantic -fsanitize=address,undefined" \
	LDFLAGS="-fsanitize=address,undefined" \
	OUT_DIR=$(OUT_DIR)/$(DEBUG_DIR) native

x86_64:
	@CROSS_CC="$(call find-cc,x86_64-linux-musl)"; \
	if [ -n "$$CROSS_CC" ]; then \
		echo "[+] Cross building with $$CROSS_CC"; \
		$(MAKE) -j$(NPROC) OUT_DIR=$(OUT_DIR)/x86_64 CC="$$CROSS_CC" \
			CFLAGS="-std=c11 -O2 -Wall -Wextra -Wpedantic -static" \
			LDFLAGS="-static"; \
	else \
		echo "Error: x86_64-linux-musl-gcc was not found"; exit 1; \
	fi

aarch64:
	@CROSS_CC="$(call find-cc,aarch64-linux-musl)"; \
	if [ -n "$$CROSS_CC" ]; then \
		echo "[+] Cross building with $$CROSS_CC"; \
		$(MAKE) -j$(NPROC) OUT_DIR=$(OUT_DIR)/aarch64 CC="$$CROSS_CC" \
			CFLAGS="-std=c11 -O2 -Wall -Wextra -Wpedantic -static" \
			LDFLAGS="-static"; \
	else \
		echo "Error: aarch64-linux-musl not found"; exit 1; \
	fi

format:
	@command -v clang-format >/dev/null 2>&1 || { echo "Error: clang-format not found"; exit 1; }
	@find $(SRC_DIR) -name '*.c' -o -name '*.h' | xargs clang-format -i
	@echo "[+] Formatted"

-include $(DEPS)
