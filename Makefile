CC = gcc
CFLAGS = -O3 -Wall -Wextra -pthread

all: sender receiver

sender: sender.c
	$(CC) $(CFLAGS) sender.c -o sender

receiver: receiver.c
	$(CC) $(CFLAGS) receiver.c -o receiver

clean:
	rm -f sender receiver