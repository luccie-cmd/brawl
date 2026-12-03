# Ironvow — `make` builds everything into dist/:
#   dist/linux/ironvow             Linux game (uses the system GLFW + OpenGL)
#   dist/linux/ironvow-server      matchmaking + relay server (fully static, any x86-64 Linux)
#   dist/windows/ironvow.exe       Windows 10/11 game (standalone)
# Requirements: a C++17 compiler + GLFW 3.3 + OpenSSL dev files for the Linux game, and
# zig (https://ziglang.org) for the Windows builds and the static server.
# Sub-targets: `make linux`, `make windows`, `make run`, `make clean`.

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
CPPFLAGS += $(shell pkg-config --cflags glfw3 openssl)
LDLIBS   += $(shell pkg-config --libs glfw3 openssl) -lGL -lm -lpthread

SRC       := $(shell find src -name '*.cpp' -not -path 'src/server/*')
OBJ       := $(SRC:src/%.cpp=build/linux/%.o)
SERVER_SRC := $(wildcard src/server/*.cpp) src/net/ws_frame.cpp
SERVER_HDR := $(wildcard src/server/*.h) src/net/ws_frame.h src/net/online_proto.h
ZIG       := $(shell command -v zig 2>/dev/null)

LINUX_GAME  := dist/linux/ironvow
LINUX_SERVER := dist/linux/ironvow-server

all: linux windows

linux: $(LINUX_GAME) $(LINUX_SERVER)

$(LINUX_GAME): $(OBJ)
	@mkdir -p $(dir $@)
	$(CXX) $(OBJ) -o $@ $(LDLIBS)

build/linux/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -MMD -MP -c $< -o $@

-include $(OBJ:.o=.d)

# Server: fully static via zig/musl when available, otherwise the host compiler
# with a statically linked C++ runtime.
$(LINUX_SERVER): $(SERVER_SRC) $(SERVER_HDR)
	@mkdir -p $(dir $@)
ifneq ($(ZIG),)
	zig c++ -target x86_64-linux-musl -std=c++17 -O2 -static $(SERVER_SRC) -o $@
else
	$(CXX) $(CXXFLAGS) $(SERVER_SRC) -o $@ -static-libstdc++ -static-libgcc
endif

# Windows game (cross-compiled with zig; incremental).
windows:
ifeq ($(ZIG),)
	@echo "zig not found - skipping Windows builds (install zig to build them)"
else
	./tools/build-windows.sh
endif

run: $(LINUX_GAME)
	./$(LINUX_GAME)

clean:
	rm -rf build dist ironvow ironvow-server

.PHONY: all linux windows run clean
