include ../include/Make.defines
PROGS = server_main

all: $(PROGS)

GameServer.o: GameServer.cpp Signal.o
	$(CC) $(CFLAGS) -c GameServer.cpp

GameRoom.o: GameRoom.cpp
	$(CC) $(CFLAGS) -c GameRoom.cpp

Signal.o: Signal.c
	gcc $(CFLAGS) -c Signal.c

clean:
	rm -f $(PROGS) *.o