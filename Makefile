include include/Make.defines
PROGS = server_main client_main

all: $(PROGS)

# server
server_main: obj/GameServer.o obj/GameRoom.o obj/Signal.o obj/SocketWrap.o server/main.cpp
	$(CC) $(CFLAGS) -o server_main server/main.cpp obj/GameServer.o obj/GameRoom.o obj/Signal.o obj/SocketWrap.o $(LIBS)

obj/GameServer.o: server/GameServer.cpp
	$(CC) $(CFLAGS) -c server/GameServer.cpp -o obj/GameServer.o

obj/GameRoom.o: server/GameRoom.cpp
	$(CC) $(CFLAGS) -c server/GameRoom.cpp -o obj/GameRoom.o

# client
client_main: obj/GameClient.o obj/SocketWrap.o obj/Signal.o client/main.cpp
	$(CC) $(CFLAGS) -o client_main client/main.cpp obj/GameClient.o obj/SocketWrap.o obj/Signal.o $(LIBS)

obj/GameClient.o: client/GameClient.cpp
	$(CC) $(CFLAGS) -c client/GameClient.cpp -o obj/GameClient.o

# common
obj/SocketWrap.o: lib/SocketWrap.cpp
	gcc $(CFLAGS) -c lib/SocketWrap.cpp -o obj/SocketWrap.o

obj/Signal.o: lib/Signal.c
	gcc $(CFLAGS) -c lib/Signal.c -o obj/Signal.o

clean:
	rm -f $(PROGS) obj/*.o