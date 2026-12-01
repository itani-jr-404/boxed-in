CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -g -pthread
OUTPUT = dotsandboxes
SOURCES = main.c game.c board.c bot.c net.c input.c
OBJECTS = $(SOURCES:.c=.o)
VFLAGS = --leak-check=full --show-leak-kinds=all --track-origins=yes

$(OUTPUT): $(OBJECTS)
	$(CC) -pthread -o $@ $^

main.o: main.c game.h board.h bot.h net.h input.h
	$(CC) $(CFLAGS) -c -o $@ $<

game.o: game.c game.h board.h bot.h net.h input.h
	$(CC) $(CFLAGS) -c -o $@ $<

board.o: board.c board.h
	$(CC) $(CFLAGS) -c -o $@ $<

bot.o: bot.c bot.h board.h
	$(CC) $(CFLAGS) -c -o $@ $<

net.o: net.c net.h
	$(CC) $(CFLAGS) -c -o $@ $<

input.o: input.c input.h
	$(CC) $(CFLAGS) -c -o $@ $<

botmatch: tests/botmatch.c bot.o board.o
	$(CC) $(CFLAGS) -o $@ $^

.PHONY: clean valgrind gdb gdb-bot gdb-net net-join match net-test drd
clean:
	rm -f *.o $(OUTPUT) botmatch

valgrind: $(OUTPUT)
	valgrind $(VFLAGS) ./$(OUTPUT) < tests/win_game.txt
	valgrind $(VFLAGS) ./$(OUTPUT) < tests/tie_game.txt
	valgrind $(VFLAGS) ./$(OUTPUT) < tests/bad_input.txt
	valgrind $(VFLAGS) ./$(OUTPUT) < tests/bot_game.txt
	valgrind $(VFLAGS) ./$(OUTPUT) < tests/bot_bad_input.txt
	valgrind $(VFLAGS) ./$(OUTPUT) < tests/net_win_host.txt > /dev/null & \
	sleep 3; valgrind $(VFLAGS) ./$(OUTPUT) < tests/net_win_join.txt > /dev/null; wait

gdb: $(OUTPUT)
	gdb -x debug/commands.gdb ./$(OUTPUT)

gdb-bot: $(OUTPUT)
	gdb -x debug/bot_commands.gdb ./$(OUTPUT)

# hosts a game in gdb; join it from another terminal (make net-join)
gdb-net: $(OUTPUT)
	gdb -x debug/net_commands.gdb ./$(OUTPUT)

net-join: $(OUTPUT)
	./$(OUTPUT) < tests/net_win_join.txt > /dev/null

# plays tests/win_game.txt over the network on this machine
net-test: $(OUTPUT)
	./$(OUTPUT) < tests/net_win_host.txt > /dev/null & \
	sleep 1; ./$(OUTPUT) < tests/net_win_join.txt | tail -n 4; wait

# checks the network thread and the lock for data races
drd: $(OUTPUT)
	valgrind --tool=drd ./$(OUTPUT) < tests/net_win_host.txt > /dev/null & \
	sleep 3; valgrind --tool=drd ./$(OUTPUT) < tests/net_win_join.txt > /dev/null; wait

match: botmatch
	./botmatch 100
