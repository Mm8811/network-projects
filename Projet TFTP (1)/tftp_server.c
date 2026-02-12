#include "tftp_server.h"
#include <stdio.h>
#include <winsock2.h>
#include <stdlib.h>
#include <string.h>
#define TFTP_PORT 50069
#define MAX_CHUNCK_SIZE 512


static void send_error_packet(SOCKET socket, struct sockaddr_in client_addr, unsigned short error_code, const char* error_msg) {
    char buffer[516];
    int msg_len = strlen(error_msg);

    buffer[0] = 0;
    buffer[1] = 5; // Opcode 5 = ERROR
    buffer[2] = (error_code >> 8) & 0xFF;
    buffer[3] = error_code & 0xFF;
    memcpy(&buffer[4], error_msg, msg_len);
    buffer[4 + msg_len] = '\0'; // Null-terminated string

    sendto(socket, buffer, 4 + msg_len + 1, 0, (struct sockaddr*)&client_addr, sizeof(client_addr));
}


static enum tftp_err send_data_packet(SOCKET socket, struct sockaddr_in client_addr, unsigned short block_num, char *data, int data_size);
static enum tftp_err receive_ack(SOCKET socket, struct sockaddr_in client_addr, unsigned short expected_block_num);
static enum tftp_err send_data(SOCKET socket, struct sockaddr_in client_addr, FILE *file) {
    unsigned short block_num = 1;
    char data[MAX_CHUNCK_SIZE];
    size_t data_size;

    // Lecture du fichier par lots de 512 octets et envoi
    while ((data_size = fread(data, 1, MAX_CHUNCK_SIZE, file)) > 0) {
        enum tftp_err result = send_data_packet(socket, client_addr, block_num, data, data_size);
        if (result != TFTPSERV_OK) {
            fprintf(stderr, "Error sending data packet\n");
            return result;
        }


        // Attente de l'acquittement du client
        result = receive_ack(socket, client_addr, block_num);
        if (result != TFTPSERV_OK) {
            fprintf(stderr, "Error receiving acknowledgment\n");
            return result;
        }

        block_num++;
    }

    return TFTPSERV_OK;
}
enum tftp_err tftp_server_init(SOCKET *sock) {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        fprintf(stderr, "Failed to initialize Winsock\n");
        return TFTPSERV_ERR;
    }

    *sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (*sock == INVALID_SOCKET) {
        fprintf(stderr, "Error creating socket\n");
        WSACleanup();
        return TFTPSERV_ERR;
    }

    struct timeval timeout;
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;
    setsockopt(*sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));


    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(TFTP_PORT);

    if (bind(*sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        fprintf(stderr, "Error binding socket\n");
        closesocket(*sock);
        WSACleanup();
        return TFTPSERV_ERR;
    }

    return TFTPSERV_OK;
}
enum tftp_err tftp_server_run(SOCKET socket) {
    struct sockaddr_in client_addr;
    int client_addr_len = sizeof(client_addr);
    char request_buffer[1024];

    while (1) {
       printf(" En attente d'une requête TFTP...\n");

        int recv_len = recvfrom(socket, request_buffer, sizeof(request_buffer), 0,
                                (struct sockaddr *)&client_addr, &client_addr_len);
        if (recv_len == SOCKET_ERROR) {
            int err = WSAGetLastError();
            printf("WSA error code: %d\n", err); // Ajoute cette ligne
            fprintf(stderr, "Error receiving data\n");
            return TFTPSERV_ERR;
        }
        printf("Received %d bytes from client %s:%d\n", recv_len,
        inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));


        // Vérifier si la requête est valide
        if (recv_len < 4 || (request_buffer[0] != 0) || ((request_buffer[1] != 1) && (request_buffer[1] != 2))) {
             send_error_packet(socket, client_addr, TFTPSERV_ILLEGAL_OPERATION, "Invalid TFTP opcode");
            continue;
        }


        char *filename = request_buffer + 2;
        char *mode = strchr(filename, '\0') + 1;


        printf("Fichier demandé : %s\n", filename);
        printf(" Mode de transfert : %s\n", mode);

        if (strcmp(mode, "octet") != 0) {
             send_error_packet(socket, client_addr, TFTPSERV_ILLEGAL_OPERATION, "Only 'octet' mode supported");
            continue;
        }

        if (request_buffer[1] == 1) {
            FILE *file = fopen(filename, "rb");
            if (!file) {
                send_error_packet(socket, client_addr, TFTPSERV_NO_SUCH_FILE, "File not found");
                continue;
            }

            enum tftp_err result = send_data(socket, client_addr, file);
            fclose(file);
            if (result != TFTPSERV_OK) {
                fprintf(stderr, "Error sending file\n");
                return result;
            }
        } else if (request_buffer[1] == 2) {
            send_error_packet(socket, client_addr, TFTPSERV_ILLEGAL_OPERATION, "Write not supported");
        }
    }

    return TFTPSERV_OK;
}

static enum tftp_err send_data_packet(SOCKET socket, struct sockaddr_in client_addr, unsigned short block_num, char *data, int data_size) {
    char packet[MAX_CHUNCK_SIZE + 4];
    packet[0] = 0;
    packet[1] = 3;
    packet[2] = (block_num >> 8) & 0xFF;
    packet[3] = block_num & 0xFF;
    memcpy(packet + 4, data, data_size);

    int send_len = sendto(socket , packet, data_size + 4, 0, (struct sockaddr *)&client_addr, sizeof(client_addr));
    if (send_len == SOCKET_ERROR) {
        fprintf(stderr, "Error sending data packet\n");
        return TFTPSERV_ERR;
    }

    return TFTPSERV_OK;
}

static enum tftp_err receive_ack(SOCKET socket, struct sockaddr_in client_addr, unsigned short expected_block_num) {
    char ack_buffer[4];
    int client_addr_len = sizeof(client_addr);

    int recv_len = recvfrom(socket, ack_buffer, sizeof(ack_buffer), 0,
                            (struct sockaddr *)&client_addr, &client_addr_len);

    if (recv_len == SOCKET_ERROR) {
        int err = WSAGetLastError();
        if (err == WSAETIMEDOUT) {
            fprintf(stderr, "Timeout waiting for ACK\n");
        } else {
            fprintf(stderr, "Error receiving acknowledgment: %d\n", err);
        }
        return TFTPSERV_ERR;
    }

    if (ack_buffer[1] == 5) {
        fprintf(stderr, "Received error from client: %s\n", ack_buffer + 4);
        return TFTPSERV_ERR;
    }

    unsigned short block = (ack_buffer[2] << 8) | ack_buffer[3];
    if (ack_buffer[0] != 0 || ack_buffer[1] != 4) {
    fprintf(stderr, "Invalid ACK format\n");
    return TFTPSERV_ERR;
}

if (block < expected_block_num) {
    // ACK dupliqué → on l'ignore
    return TFTPSERV_OK;
}

if (block > expected_block_num) {
    fprintf(stderr, "Unexpected ACK block number\n");
    return TFTPSERV_ERR;
}


    return TFTPSERV_OK;
}

















