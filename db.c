#include <stdio.h>
#include <stdlib.h>
#include "db.h"

#define DB_HOST "localhost"
#define DB_USER "aluno"
#define DB_PASS "1234"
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
