include include/Make.defines

# Output directories
OBJDIR = obj
BINDIR = .

# Target executables
SERVER = $(BINDIR)/server_main
CLIENT = $(BINDIR)/client_main
PROGS = $(SERVER) $(CLIENT)

# Source files
SERVER_SRCS = server/main.cpp
CLIENT_SRCS = client/main.cpp

# Object files - Server
SERVER_OBJS = $(OBJDIR)/GameServer.o $(OBJDIR)/GameRoom.o $(OBJDIR)/Bot.o \
              $(OBJDIR)/Character.o $(OBJDIR)/CharacterManager.o \
              $(OBJDIR)/Map.o $(OBJDIR)/Maze.o $(OBJDIR)/Tile.o \
              $(OBJDIR)/Game.o $(OBJDIR)/Item.o $(OBJDIR)/ItemManager.o \
              $(OBJDIR)/Bomb.o $(OBJDIR)/Blowdart.o \
              $(OBJDIR)/SocketWrap.o $(OBJDIR)/Signal.o

# Object files - Client
CLIENT_OBJS = $(OBJDIR)/GameClient.o $(OBJDIR)/Game.o \
              $(OBJDIR)/Character.o $(OBJDIR)/CharacterManager.o \
              $(OBJDIR)/Map.o $(OBJDIR)/Maze.o $(OBJDIR)/Tile.o \
              $(OBJDIR)/Item.o $(OBJDIR)/ItemManager.o \
              $(OBJDIR)/Bomb.o $(OBJDIR)/Blowdart.o \
              $(OBJDIR)/InputManager.o \
              $(OBJDIR)/SocketWrap.o $(OBJDIR)/Signal.o

.PHONY: all clean dirs

all: dirs $(PROGS)

dirs:
	@mkdir -p $(OBJDIR)

# ============================================================
# Server
# ============================================================
$(SERVER): $(SERVER_OBJS) $(SERVER_SRCS)
	$(CC) $(CFLAGS) -o $@ $(SERVER_SRCS) $(SERVER_OBJS) $(LIBS)

$(OBJDIR)/GameServer.o: server/GameServer.cpp include/GameServer.h include/GameRoom.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/GameRoom.o: server/GameRoom.cpp include/GameRoom.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/Bot.o: server/Bot.cpp include/Bot.h include/Character.h include/RenderConfig.h
	$(CC) $(CFLAGS) -c $< -o $@

# ============================================================
# Client
# ============================================================
$(CLIENT): $(CLIENT_OBJS) $(CLIENT_SRCS)
	$(CC) $(CFLAGS) -o $@ $(CLIENT_SRCS) $(CLIENT_OBJS) $(LIBS)

$(OBJDIR)/GameClient.o: client/GameClient.cpp include/GameClient.h
	$(CC) $(CFLAGS) -c $< -o $@

# ============================================================
# Game Logic Library (shared by client and server)
# ============================================================
$(OBJDIR)/Game.o: lib/Game.cpp include/Game.h include/Map.h include/CharacterManager.h \
                   include/ItemManager.h include/InputManager.h include/Renderer.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/Character.o: lib/Character.cpp include/Character.h include/Tile.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/CharacterManager.o: lib/CharacterManager.cpp include/CharacterManager.h \
                               include/Character.h include/Map.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/Map.o: lib/Map.cpp include/Map.h include/Maze.h include/Tile.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/Maze.o: lib/Maze.cpp include/Maze.h include/Tile.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/Tile.o: lib/Tile.cpp include/Tile.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/Item.o: lib/Item.cpp include/Item.h include/Tile.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/ItemManager.o: lib/ItemManager.cpp include/ItemManager.h include/Item.h include/Map.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/Bomb.o: lib/Bomb.cpp include/Bomb.h include/Item.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/Blowdart.o: lib/Blowdart.cpp include/Blowdart.h include/Item.h include/Character.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/InputManager.o: lib/InputManager.cpp include/InputManager.h include/Character.h
	$(CC) $(CFLAGS) -c $< -o $@

# ============================================================
# Network Library (shared by client and server)
# ============================================================
$(OBJDIR)/SocketWrap.o: lib/SocketWrap.cpp include/SocketWrap.h
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/Signal.o: lib/Signal.c include/SignalWrap.h
	gcc $(CFLAGS) -c $< -o $@

# ============================================================
# Utility targets
# ============================================================
clean:
	rm -f $(PROGS) $(OBJDIR)/*.o
	rm -rf $(OBJDIR)

rebuild: clean all

# Server-only build
server: dirs $(SERVER)

# Client-only build
client: dirs $(CLIENT)

# Run server
run-server: $(SERVER)
	./$(SERVER)

# Run client
run-client: $(CLIENT)
	./$(CLIENT)