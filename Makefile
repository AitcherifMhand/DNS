CC = gcc
all : sender receiver

sender : SendUDP.c
	$(CC) $? -o $@

receiver : ReceiveUDP.c
	$(CC) $? -o $@

clean:
	rm -f sender receiver 