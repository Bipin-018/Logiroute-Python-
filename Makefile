# LogiRoute — build file
#
# Windows 11 + MSYS2:   mingw32-make
# Linux / WSL / macOS:  make

CXX      = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -g -Iinclude
SRC      = main.cpp $(wildcard src/*.cpp)
OBJ      = $(SRC:.cpp=.o)

# Only the binary name differs by platform.
ifeq ($(OS),Windows_NT)
    TARGET = logiroute.exe
else
    TARGET = logiroute
endif

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# `rm`, not `del`, even on Windows.
#
# $(OS) reports the operating system, not the shell make will invoke. On a
# machine with MSYS2 installed, make finds sh.exe on PATH and prefers it to
# cmd.exe -- so cmd builtins like `del` are unavailable, and `2>nul` creates a
# file literally named `nul` that git cannot index (reserved device name).
# MSYS2 is required for g++ here, so sh.exe is always present, so rm always
# works. The leading `-` stops a missing-file failure from halting the build.
clean:
	-rm -f $(OBJ) logiroute logiroute.exe

.PHONY: all clean
