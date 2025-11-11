include ../Make.defines

PROGS = game map maze renderer /
        Character player bot /
		item bomb blowdart 

all: $(PROGS)

game: game.o map.o maze.o renderer.o \
	  player.o bot.o item.o bomb.o blowdart.o
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
map: map.o maze.o renderer.o
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
maze: maze.o renderer.o
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
renderer: renderer.o
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
player: player.o			
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
bot: bot.o			
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
item: item.o			
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
bomb: bomb.o		
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
blowdart: blowdart.o		
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
clean:
	-rm -f $(PROGS) *.o *~ core
	