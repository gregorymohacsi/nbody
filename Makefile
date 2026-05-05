CC      = gcc
SDL3    = deps/SDL3-3.4.4/x86_64-w64-mingw32
CFLAGS  = -O2 -Wall -Wextra -I$(SDL3)/include
LDFLAGS = -L$(SDL3)/lib -lSDL3 -lm
TARGET  = nbody
SRCS    = main.c sim.c render.c quadtree.c
OBJS    = $(SRCS:.c=.o)

$(TARGET): $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	cmd /C del /Q /F $(OBJS) $(TARGET) $(TARGET).exe 2>NUL || exit 0

.PHONY: clean
