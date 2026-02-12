#include <stdio.h>
#include <string.h>
#include <winsock2.h>

int main() {
    WSADATA wsa;
    SOCKET client;
    struct sockaddr_in serveur_addr;
    char message[1024];
    char buffer[1024];
    int taille;


    if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
        printf("Erreur WSAStartup : %d\n", WSAGetLastError());
        return 1;
    }
    printf("Winsock demarre avec succes !\n");


    client = socket(AF_INET, SOCK_STREAM, 0);
    if (client == INVALID_SOCKET) {
        printf("Erreur creation socket : %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }
    printf("Socket client cree avec succes.\n");


    serveur_addr.sin_family = AF_INET;
    serveur_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    serveur_addr.sin_port = htons(12345);


    if (connect(client, (struct sockaddr *)&serveur_addr, sizeof(serveur_addr)) == SOCKET_ERROR) {
        printf("Erreur connexion serveur : %d\n", WSAGetLastError());
        closesocket(client);
        WSACleanup();
        return 1;
    }
    printf("Connecte au serveur avec succes.\n");


    while (1) {
        printf("Entrez un message (ou tapez 'exit' pour quitter) : ");
        fgets(message, sizeof(message), stdin);


        size_t len = strlen(message);
        if (len > 0 && message[len-1] == '\n') {
            message[len-1] = '\0';
        }


        if (strcmp(message, "exit") == 0) {
            printf("Deconnexion du serveur...\n");
            break;
        }


        send(client, message, strlen(message), 0);


        taille = recv(client, buffer, sizeof(buffer), 0);
        if (taille > 0) {
            buffer[taille] = '\0';
            printf("Reponse du serveur : %s\n", buffer);
        } else {
            printf("Serveur deconnecte.\n");
            break;
        }
    }


    closesocket(client);
    WSACleanup();
    return 0;
}
