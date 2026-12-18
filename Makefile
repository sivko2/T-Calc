# T-Calc Makefile
#
# make          Build build/tcalc (build number is increased on each build)
# make clean    Remove build output (keeps the build number)
# make run      Build and run
# make install  Install to $(PREFIX)/bin

# C++ compiler
CXX ?= g++

# Compiler flags
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic

# Linker flags
LDFLAGS ?=

# Installation prefix
PREFIX ?= /usr/local

# Source directory
SRC_DIR := src

# Build directory
BUILD_DIR := build

# Object file directory
OBJ_DIR := $(BUILD_DIR)/obj

# Executable
TARGET := $(BUILD_DIR)/tcalc

# File holding the last build number
BUILD_NUMBER_FILE := $(BUILD_DIR)/build_number

# All sources except version.cpp, which is rebuilt with the new build number on each build
SRCS := $(filter-out $(SRC_DIR)/version.cpp,$(wildcard $(SRC_DIR)/*.cpp))

# Object files for SRCS
OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))

# Header files
HDRS := $(wildcard $(SRC_DIR)/*.hpp)

.PHONY: all clean run install

all: $(TARGET)

$(TARGET): $(OBJS) $(SRC_DIR)/version.cpp $(SRC_DIR)/version.hpp
	@mkdir -p $(OBJ_DIR)
	@n=$$(cat $(BUILD_NUMBER_FILE) 2>/dev/null || echo 0); n=$$((n + 1)); echo $$n > $(BUILD_NUMBER_FILE); \
		echo "Build number: $$n"
	$(CXX) $(CXXFLAGS) -DTCALC_BUILD=$$(cat $(BUILD_NUMBER_FILE)) -c $(SRC_DIR)/version.cpp -o $(OBJ_DIR)/version.o
	$(CXX) $(OBJS) $(OBJ_DIR)/version.o $(LDFLAGS) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp $(HDRS)
	@mkdir -p $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(TARGET)

run: $(TARGET)
	./$(TARGET)

install: $(TARGET)
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/tcalc
