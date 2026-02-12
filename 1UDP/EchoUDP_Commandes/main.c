#include <stdio.h>
#include <string.h>
#include <winsock2.h>
#include <time.h> 
#define RCVBUFSIZE 32

int main() {
    WSADATA wsaData;
    SOCKET sock;
    struct sockaddr_in servAddr, cliAddr;
    int cliAddrLen;
    char buffer[RCVBUFSIZE];
    char response[RCVBUFSIZE];
    int recvMsgSize;
    int iResult;
    unsigned short servPort = 7; 

    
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
    printf("Socket UDP créé avec succès.\n");

    
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servAddr.sin_port = htons(servPort);

    
    iResult = bind(sock, (struct sockaddr*)&servAddr, sizeof(servAddr));
    if (iResult == SOCKET_ERROR) {
        printf("Erreur bind : %d\n", WSAGetLastError());
        closesocket(sock);
        WSACleanup();
        return 1;
    }
    printf("Socket lié à l'adresse et au port 7.\n");

   
    while (1) {
        cliAddrLen = sizeof(cliAddr);

       
        recvMsgSize = recvfrom(sock, buffer, RCVBUFSIZE, 0, (struct sockaddr*)&cliAddr, &cliAddrLen);
        if (recvMsgSize < 0) {
            printf("Erreur recvfrom.\n");
            continue;
        }

        buffer[recvMsgSize] = '\0'; 
        printf("Message reçu de %s : %s\n", inet_ntoa(cliAddr.sin_addr), buffer);

       
        if (strcmp(buffer, "PING") == 0) {
            strcpy(response, "PONG");
        } else if (strcmp(buffer, "TIME") == 0) {
            
            time_t currentTime = time(NULL);
            struct tm* localTime = localtime(&currentTime);
            strftime(response, sizeof(response), "%H:%M:%S", localTime);
        } else if (strcmp(buffer, "HELLO") == 0) {
            strcpy(response, "Hi, client!");
        } else if (strcmp(buffer, "DATE") == 0) {
            time_t currentTime = time(NULL);
            struct tm* localTime = localtime(&currentTime);
            strftime(response, sizeof(response), "%d/%m/%Y", localTime);
        } else if (strcmp(buffer, "BYE") == 0) {
            strcpy(response, "Goodbye, client!");
        } else {
            strcpy(response, "Commande inconnue.");
        }


        
        if (sendto(sock, response, strlen(response), 0, (struct sockaddr*)&cliAddr, cliAddrLen) != strlen(response)) {
            printf("Erreur sendto.\n");
        } else {
            printf("Réponse envoyée : %s\n", response);
        }
    }

    
    closesocket(sock);
    WSACleanup();
    return 0;
}


