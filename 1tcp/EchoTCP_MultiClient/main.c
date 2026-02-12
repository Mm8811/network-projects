#include <stdio.h>
#include <winsock2.h>
#include <string.h>
#include <time.h>



int main() {
    WSADATA wsa;
    SOCKET serveur, client;
    struct sockaddr_in serveur_addr, client_addr;
    int client_len;
    char buffer[1024];
    int recu;

    
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Erreur WSAStartup : %d\n", WSAGetLastError());
        return 1;
    }
    printf("Winsock demarre avec succes !\n");

    // Création du socket TCP
    serveur = socket(AF_INET, SOCK_STREAM, 0);
    if (serveur == INVALID_SOCKET) {
        printf("Erreur creation socket : %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }
    printf("Socket serveur cree avec succes.\n");

    
    serveur_addr.sin_family = AF_INET;
    serveur_addr.sin_addr.s_addr = INADDR_ANY;
    serveur_addr.sin_port = htons(12345);

   
    if (bind(serveur, (struct sockaddr *)&serveur_addr, sizeof(serveur_addr)) == SOCKET_ERROR) {
        printf("Erreur bind : %d\n", WSAGetLastError());
        closesocket(serveur);
        WSACleanup();
        return 1;
    }
    printf("Socket associe a l'adresse et au port avec succes.\n");

    
    if (listen(serveur, 3) == SOCKET_ERROR) { // Ici, 3 clients peuvent attendre
        printf("Erreur listen : %d\n", WSAGetLastError());
        closesocket(serveur);
        WSACleanup();
        return 1;
    }
    printf("Serveur en ecoute, pret a accepter des connexions.\n");

   
    while (1) {
        client_len = sizeof(client_addr);

        
        client = accept(serveur, (struct sockaddr *)&client_addr, &client_len);
        if (client == INVALID_SOCKET) {
            printf("Erreur accept : %d\n", WSAGetLastError());
            continue; 
        }

        printf("Un client vient de se connecter.\n");

        
        char response[1024]; 

        while ((recu = recv(client, buffer, sizeof(buffer), 0)) > 0) {
            buffer[recu] = '\0'; 
            printf("Reçu du client : %s\n", buffer);

           
            if (strcmp(buffer, "PING") == 0) {
                strcpy(response, "PONG");
            } else if (strcmp(buffer, "TIME") == 0) {
                time_t currentTime = time(NULL);
                struct tm* localTime = localtime(&currentTime);
                strftime(response, sizeof(response), "%H:%M:%S", localTime);
            } else if (strcmp(buffer, "DATE") == 0) {
                time_t currentTime = time(NULL);
                struct tm* localTime = localtime(&currentTime);
                strftime(response, sizeof(response), "%d/%m/%Y", localTime);
            } else if (strcmp(buffer, "HELLO") == 0) {
                strcpy(response, "Hi, client!");
            } else if (strcmp(buffer, "BYE") == 0) {
                strcpy(response, "Goodbye, client!");
            } else {
                
                strcpy(response, buffer); 
            }
            
            send(client, response, strlen(response), 0);
        }

        printf("Client deconnecte.\n");
        closesocket(client); 
    }

    
    closesocket(serveur);
    WSACleanup();
    return 0;
}
