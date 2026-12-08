# Autoria: Pedro Cardoso da Mata (Pessoa 1)
CC      := gcc
CFLAGS  := -O2 -Wall -Wextra
LDFLAGS := -pthread -lrt

TARGET  := pipeline

SRCS    := src/main.c src/seq.c src/metricas.c \
           $(wildcard src/pipe_ipc.c) \
           $(wildcard src/shm_ipc.c)
OBJS    := $(SRCS:.c=.o)

.PHONY: all clean rebuild

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

src/%.o: src/%.c src/common.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(TARGET) src/*.o

rebuild: clean all
