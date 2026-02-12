#include <stdio.h>
#include <string.h>
#include <winsock2.h>

#define RCVBUFSIZE 32

int main() {
    WSADATA wsaData;
    SOCKET sock;
    struct sockaddr_in servAddr;
    int servAddrLen;
    char message[RCVBUFSIZE];
    char buffer[RCVBUFSIZE];
    int msgLen, recvMsgSize;
    int iResult;
    unsigned short servPort = 7; 
    const char *servIP = "127.0.0.1"; // Adresse IP du serveur (localhost)

    
    iResult = WSAStartup(MAKEWORD(2,2), &wsaData);
    if (iResult != 0) {
        printf("WSAStartup failed: %d\n", iResult);
        return 1;
    }
    printf("Winsock démarré avec succès !\n");


    sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET) {
        printf("Erreur création socket : %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }
    printf("Socket client UDP créé avec succès.\n");

    
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_addr.s_addr = inet_addr(servIP);
    servAddr.sin_port = htons(servPort);

    
    while (1) {
        printf("Entrez un message à envoyer (ou 'exit' pour quitter) : ");
        fgets(message, RCVBUFSIZE, stdin);

        
        size_t len = strlen(message);
        if (len > 0 && message[len-1] == '\n') {
            message[len-1] = '\0';
        }

        
        if (strcmp(message, "exit") == 0) {
            printf("Déconnexion...\n");
            break;
        }

        
        msgLen = strlen(message);
        if (sendto(sock, message, msgLen, 0, (struct sockaddr*)&servAddr, sizeof(servAddr)) != msgLen) {
            printf("Erreur sendto.\n");
        }

        
        servAddrLen = sizeof(servAddr);
        recvMsgSize = recvfrom(sock, buffer, RCVBUFSIZE, 0, (struct sockaddr*)&servAddr, &servAddrLen);
        if (recvMsgSize < 0) {
            printf("Erreur recvfrom.\n");
        } else {
            buffer[recvMsgSize] = '\0'; 
            printf("Réponse du serveur : %s\n", buffer);
        }
    }

    
    closesocket(sock);
    WSACleanup();
    return 0;
}


