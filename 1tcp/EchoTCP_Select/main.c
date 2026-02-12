#include <stdio.h>
#include <winsock2.h>

int main() {
    WSADATA wsa;
    SOCKET serveur, client, sock_array[FD_SETSIZE];
    struct sockaddr_in serveur_addr, client_addr;
    int client_len;
    fd_set readfds;
    int i, max_socket, activity, new_socket;
    char buffer[1024];
    int recu;

    
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Erreur WSAStartup : %d\n", WSAGetLastError());
        return 1;
    }
    printf("Winsock démarré avec succès !\n");

    
    serveur = socket(AF_INET, SOCK_STREAM, 0);
    if (serveur == INVALID_SOCKET) {
        printf("Erreur création socket : %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }
    printf("Socket serveur créé avec succès.\n");

    
    serveur_addr.sin_family = AF_INET;
    serveur_addr.sin_addr.s_addr = INADDR_ANY;
    serveur_addr.sin_port = htons(12345);

    
    if (bind(serveur, (struct sockaddr*)&serveur_addr, sizeof(serveur_addr)) == SOCKET_ERROR) {
        printf("Erreur bind : %d\n", WSAGetLastError());
        closesocket(serveur);
        WSACleanup();
        return 1;
    }
    printf("Socket lié à l'adresse et au port.\n");

    
    if (listen(serveur, 5) == SOCKET_ERROR) {
        printf("Erreur listen : %d\n", WSAGetLastError());
        closesocket(serveur);
        WSACleanup();
        return 1;
    }
    printf("Serveur en écoute sur le port 12345...\n");

    
    for (i = 0; i < FD_SETSIZE; i++) {
        sock_array[i] = 0;
    }

    
    sock_array[0] = serveur;

    
    while (1) {
        FD_ZERO(&readfds);

        
        max_socket = 0;
        for (i = 0; i < FD_SETSIZE; i++) {
            if (sock_array[i] > 0) {
                FD_SET(sock_array[i], &readfds);
                if (sock_array[i] > max_socket) {
                    max_socket = sock_array[i];
                }
            }
        }

        
        activity = select(max_socket + 1, &readfds, NULL, NULL, NULL);
        if (activity == SOCKET_ERROR) {
            printf("Erreur select : %d\n", WSAGetLastError());
            break;
        }

        
        for (i = 0; i < FD_SETSIZE; i++) {
            if (sock_array[i] > 0 && FD_ISSET(sock_array[i], &readfds)) {
                if (sock_array[i] == serveur) {
                    
                    client_len = sizeof(client_addr);
                    new_socket = accept(serveur, (struct sockaddr*)&client_addr, &client_len);
                    if (new_socket != INVALID_SOCKET) {
                        printf("Nouveau client connecté.\n");
                        
                        for (int j = 0; j < FD_SETSIZE; j++) {
                            if (sock_array[j] == 0) {
                                sock_array[j] = new_socket;
                                break;
                            }
                        }
                    }
                } else {
                    
                    recu = recv(sock_array[i], buffer, sizeof(buffer), 0);
                    if (recu <= 0) {
                        
                        printf("Client déconnecté.\n");
                        closesocket(sock_array[i]);
                        sock_array[i] = 0;
                    } else {
                        buffer[recu] = '\0';
                        printf("Reçu du client : %s\n", buffer);
                        send(sock_array[i], buffer, recu, 0);
                    }
                }
            }
        }
    }

    
    closesocket(serveur);
    WSACleanup();
    return 0;
}
