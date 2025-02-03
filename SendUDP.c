#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#define DESTPORT 7000
#define DEST_IP "127.0.0.1"

int main(void) {
    int sock, len;
    char buffer[] = "Bonjour";
    struct sockaddr_in addrDest;

    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Erreur lors de la création de la socket");
        return -1;
    }
    memset(&addrDest, 0, sizeof(addrDest));
    addrDest.sin_family = AF_INET;
    addrDest.sin_port = htons(DESTPORT);
    addrDest.sin_addr.s_addr = inet_addr(DEST_IP);
    len = sendto(sock, buffer, strlen(buffer), 0, (struct sockaddr*)&addrDest, sizeof(addrDest));
    if (len == -1) {
        perror("Erreur lors de l'envoi du message");
        close(sock);
        return -1;
    }
    printf("Message envoyé avec succès !\n");
    close(sock);
    return 0;
}
