#ifndef CRUD_H
#define CRUD_H
#include <mysql/mysql.h>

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
