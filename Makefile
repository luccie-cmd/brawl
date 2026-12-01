# Ironvow — build with `make`, run with `./ironvow`.
# Dependencies: a C++17 compiler, GLFW 3.3+ and the system OpenGL library.

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
CPPFLAGS += $(shell pkg-config --cflags glfw3)
LDLIBS   += $(shell pkg-config --libs glfw3) -lGL -lm -lpthread

SRC := $(shell find src -name '*.cpp' -not -path 'src/relay/*')
OBJ := $(SRC:src/%.cpp=build/%.o)
BIN := ironvow
RELAY_SRC := src/relay/main.cpp src/net/relay.cpp src/net/socket.cpp src/net/stun.cpp

$(BIN): $(OBJ)
	$(CXX) $(OBJ) -o $@ $(LDLIBS)

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -MMD -MP -c $< -o $@

-include $(OBJ:.o=.d)

# Standalone headless relay server: no GLFW / OpenGL needed, runs on any Linux VPS.
relay: ironvow-relay
ironvow-relay: $(RELAY_SRC) src/net/relay.h src/net/socket.h src/net/stun.h src/net/packet.h
	$(CXX) $(CXXFLAGS) $(RELAY_SRC) -o $@ -static-libstdc++ -static-libgcc

# Fully static Linux relay (musl, via zig): copy to any x86-64 Linux server and run.
relay-static:
	@mkdir -p dist/linux
	zig c++ -target x86_64-linux-musl -std=c++17 -O2 -static $(RELAY_SRC) -o dist/linux/ironvow-relay

run: $(BIN)
	./$(BIN)

# Cross-compile a standalone Windows 10/11 executable (requires zig).
windows:
	./tools/build-windows.sh

clean:
	rm -rf build dist $(BIN) ironvow-relay

.PHONY: run clean windows relay relay-static
