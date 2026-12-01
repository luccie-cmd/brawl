# Ironvow — `make` builds all four binaries into dist/:
#   dist/linux/ironvow             Linux game (uses the system GLFW + OpenGL)
#   dist/linux/ironvow-relay       Linux relay server (fully static, runs on any x86-64 Linux)
#   dist/windows/ironvow.exe       Windows 10/11 game (standalone)
#   dist/windows/ironvow-relay.exe Windows relay server (console)
# Requirements: a C++17 compiler + GLFW 3.3 dev files for the Linux game, and
# zig (https://ziglang.org) for the Windows builds and the static Linux relay.
# Sub-targets: `make linux`, `make windows`, `make run`, `make clean`.

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
CPPFLAGS += $(shell pkg-config --cflags glfw3)
LDLIBS   += $(shell pkg-config --libs glfw3) -lGL -lm -lpthread

SRC       := $(shell find src -name '*.cpp' -not -path 'src/relay/*')
OBJ       := $(SRC:src/%.cpp=build/linux/%.o)
RELAY_SRC := src/relay/main.cpp src/net/relay.cpp src/net/socket.cpp src/net/stun.cpp
RELAY_HDR := src/net/relay.h src/net/socket.h src/net/stun.h src/net/packet.h
ZIG       := $(shell command -v zig 2>/dev/null)

LINUX_GAME  := dist/linux/ironvow
LINUX_RELAY := dist/linux/ironvow-relay

all: linux windows

linux: $(LINUX_GAME) $(LINUX_RELAY)

$(LINUX_GAME): $(OBJ)
	@mkdir -p $(dir $@)
	$(CXX) $(OBJ) -o $@ $(LDLIBS)

build/linux/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -MMD -MP -c $< -o $@

-include $(OBJ:.o=.d)

# Relay: fully static via zig/musl when available, otherwise the host compiler
# with a statically linked C++ runtime.
$(LINUX_RELAY): $(RELAY_SRC) $(RELAY_HDR)
	@mkdir -p $(dir $@)
ifneq ($(ZIG),)
	zig c++ -target x86_64-linux-musl -std=c++17 -O2 -static $(RELAY_SRC) -o $@
else
	$(CXX) $(CXXFLAGS) $(RELAY_SRC) -o $@ -static-libstdc++ -static-libgcc
endif

# Windows game + relay (cross-compiled with zig; incremental).
windows:
ifeq ($(ZIG),)
	@echo "zig not found - skipping Windows builds (install zig to build them)"
else
	./tools/build-windows.sh
endif

run: $(LINUX_GAME)
	./$(LINUX_GAME)

clean:
	rm -rf build dist ironvow ironvow-relay

.PHONY: all linux windows run clean
