#ifndef DB_H
#define DB_H

#include <mysql/mysql.h>

MYSQL* db_conectar(void);
void   db_desconectar(MYSQL *conn);

#endif


#include <stdio.h>
#include <stdlib.h>
#include "db.h"

#define DB_HOST "localhost"
#define DB_USER "root"
#define DB_PASS "sua_senha"   /* altere aqui */
#define DB_NAME "escola"
#define DB_PORT 3306

MYSQL* db_conectar(void) {
    MYSQL *conn = mysql_init(NULL);
    if (!conn) {
        fprintf(stderr, "Erro ao inicializar MySQL\n");
        exit(EXIT_FAILURE);
    }
    if (!mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS,
                            DB_NAME, DB_PORT, NULL, 0)) {
        fprintf(stderr, "Erro de conexão: %s\n", mysql_error(conn));
        mysql_close(conn);
        exit(EXIT_FAILURE);
    }
    return conn;
}

void db_desconectar(MYSQL *conn) {
    if (conn) mysql_close(conn);
}


#ifndef CRUD_H
#define CRUD_H

#include <mysql/mysql.h>

/* Representa um aluno */
typedef struct {
    int   id;
    char  nome[100];
    char  matricula[20];
    char  curso[80];
    float nota;
} Aluno;

char* crud_listar   (MYSQL *conn);
char* crud_buscar   (MYSQL *conn, int id);
char* crud_inserir  (MYSQL *conn, Aluno *a);
char* crud_atualizar(MYSQL *conn, Aluno *a);
char* crud_deletar  (MYSQL *conn, int id);

#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "crud.h"

/* Retorna JSON com todos os alunos */
char* crud_listar(MYSQL *conn) {
    static char buf[8192];
    buf[0] = '\0';

    if (mysql_query(conn, "SELECT id,nome,matricula,curso,nota FROM alunos")) {
        snprintf(buf, sizeof(buf),
                 "{\"erro\":\"%s\"}", mysql_error(conn));
        return buf;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    MYSQL_ROW  row;
    strcat(buf, "[");
    int primeiro = 1;

    while ((row = mysql_fetch_row(res))) {
        if (!primeiro) strcat(buf, ",");
        char item[512];
        snprintf(item, sizeof(item),
            "{\"id\":%s,\"nome\":\"%s\","
            "\"matricula\":\"%s\","
            "\"curso\":\"%s\",\"nota\":%s}",
            row[0], row[1], row[2], row[3], row[4]);
        strcat(buf, item);
        primeiro = 0;
    }
    strcat(buf, "]");
    mysql_free_result(res);
    return buf;
}

/* Retorna JSON de um aluno pelo id */
char* crud_buscar(MYSQL *conn, int id) {
    static char buf[1024];
    char query[256];
    snprintf(query, sizeof(query),
        "SELECT id,nome,matricula,curso,nota "
        "FROM alunos WHERE id=%d", id);

    if (mysql_query(conn, query)) {
        snprintf(buf, sizeof(buf),
                 "{\"erro\":\"%s\"}", mysql_error(conn));
        return buf;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    MYSQL_ROW  row = mysql_fetch_row(res);
    if (row)
        snprintf(buf, sizeof(buf),
            "{\"id\":%s,\"nome\":\"%s\","
            "\"matricula\":\"%s\","
            "\"curso\":\"%s\",\"nota\":%s}",
            row[0], row[1], row[2], row[3], row[4]);
    else
        strcpy(buf, "{\"erro\":\"Aluno não encontrado\"}");

    mysql_free_result(res);
    return buf;
}

/* Insere um novo aluno */
char* crud_inserir(MYSQL *conn, Aluno *a) {
    static char buf[256];
    char query[512];
    snprintf(query, sizeof(query),
        "INSERT INTO alunos(nome,matricula,curso,nota) "
        "VALUES('%s','%s','%s',%.2f)",
        a->nome, a->matricula, a->curso, a->nota);

    if (mysql_query(conn, query)) {
        snprintf(buf, sizeof(buf),
                 "{\"erro\":\"%s\"}", mysql_error(conn));
        return buf;
    }
    strcpy(buf, "{\"status\":\"Aluno cadastrado com sucesso\"}");
    return buf;
}

/* Atualiza dados de um aluno */
char* crud_atualizar(MYSQL *conn, Aluno *a) {
    static char buf[256];
    char query[512];
    snprintf(query, sizeof(query),
        "UPDATE alunos SET nome='%s',matricula='%s',"
        "curso='%s',nota=%.2f WHERE id=%d",
        a->nome, a->matricula, a->curso, a->nota, a->id);

    if (mysql_query(conn, query)) {
        snprintf(buf, sizeof(buf),
                 "{\"erro\":\"%s\"}", mysql_error(conn));
        return buf;
    }
    strcpy(buf, "{\"status\":\"Aluno atualizado com sucesso\"}");
    return buf;
}

/* Remove um aluno pelo id */
char* crud_deletar(MYSQL *conn, int id) {
    static char buf[256];
    char query[128];
    snprintf(query, sizeof(query),
             "DELETE FROM alunos WHERE id=%d", id);

    if (mysql_query(conn, query)) {
        snprintf(buf, sizeof(buf),
                 "{\"erro\":\"%s\"}", mysql_error(conn));
        return buf;
    }
    strcpy(buf, "{\"status\":\"Aluno removido com sucesso\"}");
    return buf;
}

/* server.h */
#ifndef SERVER_H
#define SERVER_H
void servidor_iniciar(int porta);
#endif

/* server.c */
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
    printf("Servidor rodando em http://localhost:%d\n", porta);

    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        char req[BUFFER] = {0};
        read(client_fd, req, sizeof(req) - 1);
        router_processar(client_fd, req);   /* delega ao router */
        close(client_fd);
    }
}

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "router.h"
#include "crud.h"
#include "db.h"

/* Envia resposta HTTP */
static void responder(int fd, const char *tipo,
                      const char *corpo) {
    char header[512];
    snprintf(header, sizeof(header),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: %s\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Content-Length: %zu\r\n\r\n",
        tipo, strlen(corpo));
    write(fd, header, strlen(header));
    write(fd, corpo,  strlen(corpo));
}

/* Lê o HTML e serve ao navegador */
static void servir_html(int fd) {
    FILE *f = fopen("index.html", "r");
    if (!f) { responder(fd, "text/plain", "index.html não encontrado"); return; }
    char buf[16384] = {0};
    fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    responder(fd, "text/html; charset=utf-8", buf);
}

/* Extrai o body da requisição HTTP */
static char* extrair_body(char *req) {
    char *p = strstr(req, "\r\n\r\n");
    return p ? p + 4 : NULL;
}

/* Parser simples de campo JSON string */
static void json_str(const char *json, const char *campo,
                     char *dest, int tam) {
    char chave[64];
    snprintf(chave, sizeof(chave), "\"%s\":\"", campo);
    const char *p = strstr(json, chave);
    if (!p) { dest[0] = '\0'; return; }
    p += strlen(chave);
    int i = 0;
    while (*p && *p != '"' && i < tam - 1) dest[i++] = *p++;
    dest[i] = '\0';
}

/* Parser simples de campo JSON numérico */
static float json_float(const char *json, const char *campo) {
    char chave[64];
    snprintf(chave, sizeof(chave), "\"%s\":", campo);
    const char *p = strstr(json, chave);
    return p ? atof(p + strlen(chave)) : 0;
}

void router_processar(int fd, char *req) {
    MYSQL *conn = db_conectar();

    /* GET / → serve o HTML */
    if (strncmp(req, "GET / ", 6) == 0) {
        servir_html(fd);

    /* GET /alunos → lista todos */
    } else if (strncmp(req, "GET /alunos ", 12) == 0) {
        responder(fd, "application/json", crud_listar(conn));

    /* POST /alunos → cadastra */
    } else if (strncmp(req, "POST /alunos ", 13) == 0) {
        char *body = extrair_body(req);
        Aluno a = {0};
        json_str(body, "nome",       a.nome,       100);
        json_str(body, "matricula",  a.matricula,   20);
        json_str(body, "curso",      a.curso,        80);
        a.nota = json_float(body, "nota");
        responder(fd, "application/json", crud_inserir(conn, &a));

    /* PUT /alunos → atualiza */
    } else if (strncmp(req, "PUT /alunos ", 12) == 0) {
        char *body = extrair_body(req);
        Aluno a = {0};
        a.id = (int)json_float(body, "id");
        json_str(body, "nome",       a.nome,      100);
        json_str(body, "matricula",  a.matricula,  20);
        json_str(body, "curso",      a.curso,       80);
        a.nota = json_float(body, "nota");
        responder(fd, "application/json", crud_atualizar(conn, &a));

    /* DELETE /alunos?id=N → remove */
    } else if (strncmp(req, "DELETE /alunos?id=", 18) == 0) {
        int id = atoi(req + 18);
        responder(fd, "application/json", crud_deletar(conn, id));

    } else {
        responder(fd, "text/plain", "Rota não encontrada");
    }

    db_desconectar(conn);
}


#include "server.h"

int main(void) {
    servidor_iniciar(8080);
    return 0;
}


<!DOCTYPE html>
<html lang="pt-br">
<head>
  <meta charset="UTF-8">
  <title>Cadastro de Alunos</title>
  <style>
    body { font-family: sans-serif; max-width: 800px; margin: 40px auto; padding: 0 20px; }
    h1   { color: #333; }
    input, button { padding: 8px; margin: 4px; border-radius: 4px; border: 1px solid #ccc; }
    button { background: #4a90e2; color: #fff; border: none; cursor: pointer; }
    button.del { background: #e24a4a; }
    table  { width: 100%; border-collapse: collapse; margin-top: 20px; }
    th, td { border: 1px solid #ddd; padding: 10px; text-align: left; }
    th     { background: #f5f5f5; }
  </style>
</head>
<body>
  <h1>Cadastro de Alunos</h1>

  <h3 id="form-titulo">Novo Aluno</h3>
  <input id="id"         type="hidden">
  <input id="nome"       placeholder="Nome completo">
  <input id="matricula"  placeholder="Matrícula">
  <input id="curso"      placeholder="Curso">
  <input id="nota"       placeholder="Nota" type="number" step="0.1">
  <button onclick="salvar()">Salvar</button>
  <button onclick="limpar()">Limpar</button>

  <table>
    <thead>
      <tr><th>ID</th><th>Nome</th><th>Matrícula</th>
          <th>Curso</th><th>Nota</th><th>Ações</th></tr>
    </thead>
    <tbody id="tabela"></tbody>
  </table>

  <script>
    const API = 'http://localhost:8080';

    async function listar() {
      const res  = await fetch(`${API}/alunos`);
      const data = await res.json();
      const tb   = document.getElementById('tabela');
      tb.innerHTML = '';
      data.forEach(a => {
        tb.innerHTML += `
          <tr>
            <td>${a.id}</td>
            <td>${a.nome}</td>
            <td>${a.matricula}</td>
            <td>${a.curso}</td>
            <td>${a.nota}</td>
            <td>
              <button onclick="editar(${a.id},'${a.nome}',
                '${a.matricula}','${a.curso}',${a.nota})">Editar</button>
              <button class="del" onclick="deletar(${a.id})">Excluir</button>
            </td>
          </tr>`;
      });
    }

    async function salvar() {
      const id   = document.getElementById('id').value;
      const body = {
        nome:      document.getElementById('nome').value,
        matricula: document.getElementById('matricula').value,
        curso:     document.getElementById('curso').value,
        nota:      parseFloat(document.getElementById('nota').value)
      };
      if (id) body.id = parseInt(id);

      await fetch(`${API}/alunos`, {
        method:  id ? 'PUT' : 'POST',
        headers: { 'Content-Type': 'application/json' },
        body:    JSON.stringify(body)
      });
      limpar();
      listar();
    }

    function editar(id, nome, matricula, curso, nota) {
      document.getElementById('id').value        = id;
      document.getElementById('nome').value      = nome;
      document.getElementById('matricula').value = matricula;
      document.getElementById('curso').value     = curso;
      document.getElementById('nota').value      = nota;
      document.getElementById('form-titulo').textContent = 'Editar Aluno';
    }

    async function deletar(id) {
      if (!confirm('Excluir este aluno?')) return;
      await fetch(`${API}/alunos?id=${id}`, { method: 'DELETE' });
      listar();
    }

    function limpar() {
      ['id','nome','matricula','curso','nota'].forEach(
        id => document.getElementById(id).value = '');
      document.getElementById('form-titulo').textContent = 'Novo Aluno';
    }

    listar();   // carrega a tabela ao abrir a página
  </script>
</body>
</html>



