# Makefile - Trabalho 1
CC      := gcc
CFLAGS  := -std=c17 -O2 -Wall -Wextra -Wpedantic -Iinclude
LDFLAGS := -lm
BUILD   := build
BIN     := bin
TARGET  := $(BIN)/trabalho1

SRC := $(wildcard src/*.c)
OBJ := $(patsubst src/%.c,$(BUILD)/%.o,$(SRC))

.PHONY: all run clean dirs

all: dirs $(TARGET)

dirs:
	@mkdir -p $(BUILD) $(BIN)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

$(BUILD)/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(TARGET)

clean:
	@rm -rf $(BUILD) $(BIN)
