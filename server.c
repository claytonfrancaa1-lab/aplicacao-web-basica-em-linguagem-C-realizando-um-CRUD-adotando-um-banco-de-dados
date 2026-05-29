#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "server.h"
#include "router.h"

#define BUFFER 8192

void servidor_iniciar(int porta) {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in addr = {
        .sin_family      = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port        = htons(porta)
    };
    bind(server_fd, (struct sockaddr*)&addr, sizeof(addr));
    listen(server_fd, 10);
    printf("Servidor rodando em http://localhost:8080\n");
    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        char req[BUFFER] = {0};
        read(client_fd, req, sizeof(req) - 1);
        router_processar(client_fd, req);
        close(client_fd);
    }
}
