CC      ?= gcc
CFLAGS  := -O2 -Wall -Wextra -std=c11 -MMD -MP $(shell pkg-config --cflags raylib)
LDFLAGS := -rdynamic $(shell pkg-config --libs raylib) -lm

TARGET  := sailor_star
COMMON_SRCS := src/main.c \
               src/astar.c \
               src/ui.c \
               src/mode_materi.c \
               src/mode_manual.c \
               src/mode_race.c \
               src/mode_lab.c
SRCS    := $(COMMON_SRCS) src/wayland_compat.c
OBJS    := $(SRCS:.c=.o)
DEPS    := $(OBJS:.o=.d)

# WebAssembly (Emscripten) configuration
EMSDK_ENV      ?= $(HOME)/.local/share/emsdk/emsdk_env.sh
RAYLIB_WEB_DIR ?= raylib-web/src
WEB_OUT_DIR    := dist
WEB_FLAGS      := -Os -Wall -Wextra -std=c11 -DPLATFORM_WEB \
                  -I$(RAYLIB_WEB_DIR) \
                  -sUSE_GLFW=3 \
                  -sTOTAL_MEMORY=67108864 \
                  -sFORCE_FILESYSTEM=1 \
                  -sEXPORTED_RUNTIME_METHODS=ccall \
                  -sMINIFY_HTML=0 \
                  --preload-file assets \
                  --shell-file web/shell.html

.PHONY: all run web web-serve test clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPS)

run: $(TARGET)
	./$(TARGET)

web: $(COMMON_SRCS) web/shell.html $(RAYLIB_WEB_DIR)/libraylib.web.a
	@mkdir -p $(WEB_OUT_DIR)
	bash -c 'if ! command -v emcc >/dev/null 2>&1 && [ -f "$(EMSDK_ENV)" ]; then EMSDK_QUIET=1 source "$(EMSDK_ENV)"; fi; \
	emcc $(COMMON_SRCS) $(RAYLIB_WEB_DIR)/libraylib.web.a $(WEB_FLAGS) -o $(WEB_OUT_DIR)/index.html'

web-serve: web
	@echo "Buka http://localhost:8080 di browser Anda (Ctrl+C untuk berhenti)..."
	python3 -m http.server 8080 --directory $(WEB_OUT_DIR)

test: src/astar.c tests/test_astar.c
	$(CC) -O2 -Wall -Wextra -std=c11 src/astar.c tests/test_astar.c -lm -o tests/test_astar
	./tests/test_astar

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET) tests/test_astar
	rm -rf $(WEB_OUT_DIR)
