CC = gcc
all : sender receiver DNSsimple DNS
sender : SendUDP.c
	$(CC) $? -o $@

receiver : ReceiveUDP.c
	$(CC) $? -o $@
DNSsimple : DNSsimple.c
	$(CC) $? -o $@
DNS: DNS.c
	$(CC) $? -o $@
clean:
	rm -f sender receiver 
