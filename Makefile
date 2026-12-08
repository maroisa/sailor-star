CC      ?= gcc
CFLAGS  := -O2 -Wall -Wextra -std=c11 -MMD -MP $(shell pkg-config --cflags raylib)
LDFLAGS := -rdynamic $(shell pkg-config --libs raylib) -lm

TARGET  := sailor_star
SRCS    := src/main.c \
           src/astar.c \
           src/ui.c \
           src/mode_manual.c \
           src/mode_race.c \
           src/mode_lab.c \
           src/mode_bugs.c \
           src/wayland_compat.c
OBJS    := $(SRCS:.c=.o)
DEPS    := $(OBJS:.o=.d)

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPS)

run: $(TARGET)
	./$(TARGET)

test: src/astar.c tests/test_astar.c
	$(CC) -O2 -Wall -Wextra -std=c11 src/astar.c tests/test_astar.c -lm -o tests/test_astar
	./tests/test_astar

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET) tests/test_astar
