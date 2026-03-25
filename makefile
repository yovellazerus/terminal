# =====================================================================
# Simple Makefile for SDL2 project with run target
# =====================================================================

# Compiler
CC = gcc

# Compiler flags
CFLAGS = -Wall -Wextra -O2 `sdl2-config --cflags`
LDFLAGS = `sdl2-config --libs`

# Directories
SRC_DIR = src
BIN_DIR = bin
OBJ_DIR = $(BIN_DIR)/obj

# Executable name
TARGET = $(BIN_DIR)/demo

# All .c source files
SRCS := $(wildcard $(SRC_DIR)/*.c)

# Corresponding object files in bin/obj/
OBJS := $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))

# =====================================================================
# Rules
# =====================================================================

all: $(TARGET)

# Link executable
$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

# Compile each .c into corresponding .o
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Create bin directories if they don't exist
$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Run the program
run: $(TARGET)
	$(TARGET)

# Clean generated files
clean:
	rm -rf $(BIN_DIR)/*

# Phony targets
.PHONY: all clean run