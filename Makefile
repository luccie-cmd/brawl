# Ironvow — build with `make`, run with `./ironvow`.
# Dependencies: a C++17 compiler, GLFW 3.3+ and the system OpenGL library.

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
CPPFLAGS += $(shell pkg-config --cflags glfw3)
LDLIBS   += $(shell pkg-config --libs glfw3) -lGL -lm -lpthread

SRC := $(shell find src -name '*.cpp')
OBJ := $(SRC:src/%.cpp=build/%.o)
BIN := ironvow

$(BIN): $(OBJ)
	$(CXX) $(OBJ) -o $@ $(LDLIBS)

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -MMD -MP -c $< -o $@

-include $(OBJ:.o=.d)

run: $(BIN)
	./$(BIN)

# Cross-compile a standalone Windows 10/11 executable (requires zig).
windows:
	./tools/build-windows.sh

clean:
	rm -rf build dist $(BIN)

.PHONY: run clean windows
