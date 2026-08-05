CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -pedantic -O2
TARGET := reactor_server_codex
HEADERS := $(wildcard *.hpp)

$(TARGET): main.cc $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ main.cc

.PHONY: clean
clean:
	rm -f $(TARGET)
