#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "crud.h"

char* crud_listar(MYSQL *conn) {
    static char buf[8192];
    buf[0] = '\0';
    if (mysql_query(conn, "SELECT id,nome,matricula,curso,nota FROM alunos")) {
        snprintf(buf, sizeof(buf), "{\"erro\":\"%s\"}", mysql_error(conn));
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
            "{\"id\":%s,\"nome\":\"%s\",\"matricula\":\"%s\",\"curso\":\"%s\",\"nota\":%s}",
            row[0], row[1], row[2], row[3], row[4]);
        strcat(buf, item);
        primeiro = 0;
    }
    strcat(buf, "]");
    mysql_free_result(res);
    return buf;
}

char* crud_buscar(MYSQL *conn, int id) {
    static char buf[1024];
    char query[256];
    snprintf(query, sizeof(query),
        "SELECT id,nome,matricula,curso,nota FROM alunos WHERE id=%d", id);
    if (mysql_query(conn, query)) {
        snprintf(buf, sizeof(buf), "{\"erro\":\"%s\"}", mysql_error(conn));
        return buf;
    }
    MYSQL_RES *res = mysql_store_result(conn);
    MYSQL_ROW  row = mysql_fetch_row(res);
    if (row)
        snprintf(buf, sizeof(buf),
            "{\"id\":%s,\"nome\":\"%s\",\"matricula\":\"%s\",\"curso\":\"%s\",\"nota\":%s}",
            row[0], row[1], row[2], row[3], row[4]);
    else
        strcpy(buf, "{\"erro\":\"Aluno não encontrado\"}");
    mysql_free_result(res);
    return buf;
}

char* crud_inserir(MYSQL *conn, Aluno *a) {
    static char buf[256];
    char query[512];
    snprintf(query, sizeof(query),
        "INSERT INTO alunos(nome,matricula,curso,nota) VALUES('%s','%s','%s',%.2f)",
        a->nome, a->matricula, a->curso, a->nota);
    if (mysql_query(conn, query)) {
        snprintf(buf, sizeof(buf), "{\"erro\":\"%s\"}", mysql_error(conn));
        return buf;
    }
    strcpy(buf, "{\"status\":\"Aluno cadastrado com sucesso\"}");
    return buf;
}

char* crud_atualizar(MYSQL *conn, Aluno *a) {
    static char buf[256];
    char query[512];
    snprintf(query, sizeof(query),
        "UPDATE alunos SET nome='%s',matricula='%s',curso='%s',nota=%.2f WHERE id=%d",
        a->nome, a->matricula, a->curso, a->nota, a->id);
    if (mysql_query(conn, query)) {
        snprintf(buf, sizeof(buf), "{\"erro\":\"%s\"}", mysql_error(conn));
        return buf;
    }
    strcpy(buf, "{\"status\":\"Aluno atualizado com sucesso\"}");
    return buf;
}

char* crud_deletar(MYSQL *conn, int id) {
    static char buf[256];
    char query[128];
    snprintf(query, sizeof(query), "DELETE FROM alunos WHERE id=%d", id);
    if (mysql_query(conn, query)) {
        snprintf(buf, sizeof(buf), "{\"erro\":\"%s\"}", mysql_error(conn));
        return buf;
    }
    strcpy(buf, "{\"status\":\"Aluno removido com sucesso\"}");
    return buf;
}
