CC      = gcc
CFLAGS  = -Wall -Wextra -Iinclude
OBJS    = src/ipc.o src/log.o
TARGETS = server client

all: $(TARGETS)

server: app/server.c $(OBJS)
	$(CC) $(CFLAGS) app/server.c $(OBJS) -o server

client: app/client.c $(OBJS)
	$(CC) $(CFLAGS) app/client.c $(OBJS) -o client

src/ipc.o: src/ipc.c include/ipc.h include/common.h
	$(CC) $(CFLAGS) -c src/ipc.c -o src/ipc.o

src/log.o: src/log.c include/log.h include/common.h
	$(CC) $(CFLAGS) -c src/log.c -o src/log.o

clean:
	rm -f $(OBJS) $(TARGETS)

.PHONY: all clean
