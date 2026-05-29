#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "router.h"
#include "crud.h"
#include "db.h"

static void responder(int fd, const char *tipo, const char *corpo) {
    char header[768];
    snprintf(header, sizeof(header),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: %s\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Content-Length: %zu\r\n\r\n",
        tipo, strlen(corpo));
    write(fd, header, strlen(header));
    write(fd, corpo,  strlen(corpo));
}

static void servir_html(int fd) {
    FILE *f = fopen("index.html", "r");
    if (!f) { responder(fd, "text/plain", "index.html nao encontrado"); return; }
    char buf[16384] = {0};
    fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    responder(fd, "text/html; charset=utf-8", buf);
}

static char* extrair_body(char *req) {
    char *p = strstr(req, "\r\n\r\n");
    return p ? p + 4 : NULL;
}

static void json_str(const char *json, const char *campo, char *dest, int tam) {
    char chave[64];
    snprintf(chave, sizeof(chave), "\"%s\":\"", campo);
    const char *p = strstr(json, chave);
    if (!p) { dest[0] = '\0'; return; }
    p += strlen(chave);
    int i = 0;
    while (*p && *p != '"' && i < tam - 1) dest[i++] = *p++;
    dest[i] = '\0';
}

static float json_float(const char *json, const char *campo) {
    char chave[64];
    snprintf(chave, sizeof(chave), "\"%s\":", campo);
    const char *p = strstr(json, chave);
    return p ? atof(p + strlen(chave)) : 0;
}

void router_processar(int fd, char *req) {
    if (strncmp(req, "OPTIONS ", 8) == 0) {
        responder(fd, "text/plain", "");
        return;
    }
    MYSQL *conn = db_conectar();
    if      (strncmp(req, "GET / ",         6)  == 0) servir_html(fd);
    else if (strncmp(req, "GET /alunos ",  12)  == 0) responder(fd, "application/json", crud_listar(conn));
    else if (strncmp(req, "POST /alunos ", 13)  == 0) {
        char *body = extrair_body(req);
        Aluno a = {0};
        json_str(body, "nome",      a.nome,      100);
        json_str(body, "matricula", a.matricula,  20);
        json_str(body, "curso",     a.curso,       80);
        a.nota = json_float(body, "nota");
        responder(fd, "application/json", crud_inserir(conn, &a));
    } else if (strncmp(req, "PUT /alunos ", 12) == 0) {
        char *body = extrair_body(req);
        Aluno a = {0};
        a.id = (int)json_float(body, "id");
        json_str(body, "nome",      a.nome,      100);
        json_str(body, "matricula", a.matricula,  20);
        json_str(body, "curso",     a.curso,       80);
        a.nota = json_float(body, "nota");
        responder(fd, "application/json", crud_atualizar(conn, &a));
    } else if (strncmp(req, "DELETE /alunos?id=", 18) == 0) {
        int id = atoi(req + 18);
        responder(fd, "application/json", crud_deletar(conn, id));
    } else {
        responder(fd, "text/plain", "Rota nao encontrada");
    }
    db_desconectar(conn);
}
