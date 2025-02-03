#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#define SIZE 50
#define DESTPORT 7000

int main() {
    int sock, bindRet, recvRet;
    char buffer[SIZE];
    struct sockaddr_in addrTrgt, addrSrc;
    socklen_t addrLen = sizeof(addrSrc);
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Erreur lors de la création de la socket");
        return -1;
    }
    memset(&addrTrgt, 0, sizeof(addrTrgt));
    addrTrgt.sin_family = AF_INET;
    addrTrgt.sin_port = htons(DESTPORT);
    addrTrgt.sin_addr.s_addr = INADDR_ANY;
    bindRet = bind(sock, (struct sockaddr*)&addrTrgt, sizeof(addrTrgt));
    if (bindRet < 0) {
        perror("Erreur lors du bind");
        close(sock);
        return -1;
    }
    recvRet = recvfrom(sock, buffer, SIZE, MSG_WAITALL, (struct sockaddr*)&addrSrc, &addrLen);
    if (recvRet < 0) {
        perror("Erreur lors de la réception du message");
        close(sock);
        return -1;
    }

    buffer[recvRet] = '\0';
    printf("Message reçu : %s\n", buffer);
    printf("Expéditeur : %s:%d\n", inet_ntoa(addrSrc.sin_addr), ntohs(addrSrc.sin_port));
    close(sock);
    return 0;
}
