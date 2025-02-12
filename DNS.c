#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>

#define NS_ANSWER_MAXLEN 512
const char *hexdump_strsep = "-----------------------------------------------\t================\n";

/* Fonction pour construire la section QNAME d'une requête DNS */
void build_qname(const char *hostname, unsigned char *qname, int *qname_len) {
    char *token = strtok((char *)hostname, ".");
    *qname_len = 0;
    
    while(token != NULL) {
        int len = strlen(token);
        qname[(*qname_len)++] = len;
        memcpy(qname + *qname_len, token, len);
        *qname_len += len;
        token = strtok(NULL, ".");
    }
    qname[(*qname_len)++] = 0; // Marqueur de fin
}

/* Fonction pour créer une requête DNS */
void build_dns_query(const char *hostname, unsigned char *query, int *query_len) {
    // Entête DNS (identique à DNSsimple.c)
    unsigned char header[] = {
        0x08, 0xbb, 0x01, 0x00, // ID + Flags
        0x00, 0x01, 0x00, 0x00, // QDCOUNT=1, autres=0
        0x00, 0x00, 0x00, 0x00
    };
    memcpy(query, header, 12);
    
    // Construction dynamique du QNAME
    unsigned char qname[255];
    int qname_len;
    build_qname(hostname, qname, &qname_len);
    
    // Copie QNAME + QTYPE + QCLASS
    memcpy(query + 12, qname, qname_len);
    query[12 + qname_len] = 0x00;
    query[13 + qname_len] = 0x01; // QTYPE=A
    query[14 + qname_len] = 0x00;
    query[15 + qname_len] = 0x01; // QCLASS=IN
    
    *query_len = 16 + qname_len;
}

/* Fonction pour parser la réponse DNS et extraire l'IPv4 */
void parse_dns_response(unsigned char *response, int len) {
    // Vérification de l'en-tête
    int ancount = (response[6] << 8) | response[7];
    printf("Réponses trouvées: %d\n", ancount);
    
    // Positionnement après l'en-tête (12) et la question
    int pos = 12;
    while(response[pos] != 0) pos++;    // Skip QNAME
    pos += 4;                           // Skip QTYPE + QCLASS
    
    // Parcours des réponses
    for(int i = 0; i < ancount; i++) {
        // Gestion de la compression DNS (RFC 1035 4.1.4)
        if((response[pos] & 0xC0) == 0xC0) {
            pos += 2; // Pointeur, on ignore le nom
        } else {
            while(response[pos] != 0) pos++; // Skip nom
            pos++;
        }
        
        // Extraction des métadonnées
        unsigned short type = (response[pos] << 8) | response[pos+1];
        pos += 10; // Skip CLASS, TTL, RDLENGTH
        
        if(type == 0x0001) { // Type A (IPv4)
            printf("IPv4: %d.%d.%d.%d\n", 
                response[pos], response[pos+1], 
                response[pos+2], response[pos+3]);
            return;
        } else if(type == 0x0005) { // Type CNAME
            pos += (response[pos-2] << 8) | response[pos-1];
        } else {
            pos += (response[pos-2] << 8) | response[pos-1];
        }
    }
}

int main(int argc, char **argv) {
    if(argc != 2) {
        printf("Usage: %s <hostname>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    unsigned char query[512], answer[NS_ANSWER_MAXLEN];
    int query_len;
    
    // Construction de la requête
    build_dns_query(argv[1], query, &query_len);
    
    // Configuration du socket (identique à DNSsimple.c)
    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    
    if(getaddrinfo("resolv1.univ-lille.fr", "53", &hints, &res) != 0) {
        perror("getaddrinfo");
        exit(EXIT_FAILURE);
    }
    
    int sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if(sock < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }
    
    // Envoi/Réception
    sendto(sock, query, query_len, 0, res->ai_addr, res->ai_addrlen);
    ssize_t ans_len = recvfrom(sock, answer, NS_ANSWER_MAXLEN, 0, NULL, NULL);
    
    // Analyse
    parse_dns_response(answer, ans_len);
    
    close(sock);
    freeaddrinfo(res);
    return EXIT_SUCCESS;
}
