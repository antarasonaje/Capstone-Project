# ─────────────────────────────────────────────────────────────────────
# Makefile - Hybrid Inventory Manager
#
# Compiles the C data layer and C++ UI layer into a single executable.
# Supports both GCC/MinGW (Linux/macOS/Windows) toolchains.
# ─────────────────────────────────────────────────────────────────────

CC       = gcc
CXX      = g++
CFLAGS   = -Wall -Wextra -std=c11
CXXFLAGS = -Wall -Wextra -std=c++17
TARGET   = inventory_app

# On Windows, add .exe extension
ifeq ($(OS),Windows_NT)
    TARGET := $(TARGET).exe
endif

# Object files
OBJS = inventory.o

.PHONY: all clean run

all: $(TARGET)

# Compile C data layer
inventory.o: inventory.c inventory.h
	$(CC) $(CFLAGS) -c inventory.c -o inventory.o

# Link C++ UI with C object file
$(TARGET): main.cpp inventory.o inventory.h
	$(CXX) $(CXXFLAGS) main.cpp inventory.o -o $(TARGET)

# Run the application
run: $(TARGET)
	./$(TARGET)

# Clean build artifacts
clean:
	rm -f $(OBJS) $(TARGET) inventory.dat

# Clean only the data file (reset inventory)
reset:
	rm -f inventory.dat
