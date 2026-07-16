# LogiRoute — build file
#
# Windows 11 + MSYS2:   mingw32-make
# Linux / WSL / macOS:  make

CXX      = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -g -Iinclude
SRC      = main.cpp $(wildcard src/*.cpp)
OBJ      = $(SRC:.cpp=.o)

ifeq ($(OS),Windows_NT)
    TARGET  = logiroute.exe
    CLEANUP = -del /Q logiroute.exe 2>nul & del /Q *.o 2>nul & del /Q src\*.o 2>nul
else
    TARGET  = logiroute
    CLEANUP = rm -f $(OBJ) $(TARGET)
endif

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	$(CLEANUP)

.PHONY: all clean
