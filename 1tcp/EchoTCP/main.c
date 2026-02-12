#include <stdio.h>
#include <winsock2.h>

int main() {
    WSADATA wsa;
    SOCKET serveur, client;

    )
    struct sockaddr_in serveur_addr;


    struct sockaddr_in client_addr;
    int client_len = sizeof(client_addr);

    char buffer[1024];
    int recu;



    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Erreur WSAStartup : %d\n", WSAGetLastError());

        return 1;
    }





    serveur = socket(AF_INET, SOCK_STREAM, 0);

    if (serveur == INVALID_SOCKET) {
        printf("Erreur creation socket : %d\n", WSAGetLastError());
        return 1;
    }






    serveur_addr.sin_family = AF_INET;
    serveur_addr.sin_addr.s_addr = INADDR_ANY;
    serveur_addr.sin_port = htons(12345);





    if (bind(serveur, (struct sockaddr *)&serveur_addr, sizeof(serveur_addr)) == SOCKET_ERROR) {
        printf("Erreur bind : %d\n", WSAGetLastError());
        closesocket(serveur);
        WSACleanup();
        return 1;
    }






    if (listen(serveur, 1) == SOCKET_ERROR) {
        printf("Erreur listen : %d\n", WSAGetLastError());
        closesocket(serveur);
        WSACleanup();
        return 1;
    }

    printf("Serveur en ecoute, pret a accepter des connexions.\n");





    client = accept(serveur, (struct sockaddr *)&client_addr, &client_len);
    if (client == INVALID_SOCKET) {
        printf("Erreur accept : %d\n", WSAGetLastError());
        closesocket(serveur);
        WSACleanup();
        return 1;
    }

    printf("Client connecte avec succees.\n");




    while ((recu = recv(client, buffer, sizeof(buffer), 0)) > 0) {
        buffer[recu] = '\0';
        printf("Reçu : %s\n", buffer);


        send(client, buffer, recu, 0);
    }


    printf("Connexion client terminée.\n");


    closesocket(client);
    closesocket(serveur);


    WSACleanup();
    return 0;
}
