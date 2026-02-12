#include "tftp_server.h"
#include <stdio.h>
#include <winsock2.h>

int main() {
    SOCKET server_socket;
    enum tftp_err init_result = tftp_server_init(&server_socket);
    if (init_result != TFTPSERV_OK) {
        fprintf(stderr, "Error initializing TFTP server\n");
        return EXIT_FAILURE;
    }

    printf("TFTP server initialized\n");

    enum tftp_err run_result = tftp_server_run(server_socket);
    if (run_result != TFTPSERV_OK) {
        fprintf(stderr, "Error running TFTP server\n");
        closesocket(server_socket);
        WSACleanup();
        return EXIT_FAILURE;
    }

    closesocket(server_socket);
    WSACleanup();

    return EXIT_SUCCESS;
}
