# ============================================================================
# SAYN ATM System v3.0 — Makefile
# Works on Linux, macOS and Windows (MinGW/MSYS2).
# ============================================================================

CC       ?= gcc
STD      := -std=c11
WARN     := -Wall -Wextra -Wpedantic -Werror
OPT      := -O2
INCLUDE  := -Iinclude
CFLAGS   := $(STD) $(WARN) $(OPT) $(INCLUDE)

SRC_DIR  := src
BUILD_DIR:= build
BIN_DIR  := bin

SOURCES  := $(wildcard $(SRC_DIR)/*.c)
OBJECTS  := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SOURCES))

ifeq ($(OS),Windows_NT)
    TARGET := $(BIN_DIR)/atm.exe
    LDLIBS := -lwinmm
else
    TARGET := $(BIN_DIR)/atm
    LDLIBS :=
endif

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJECTS) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(OBJECTS) -o $@ $(LDLIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR) $(BIN_DIR):
	mkdir -p $@

run: all
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
