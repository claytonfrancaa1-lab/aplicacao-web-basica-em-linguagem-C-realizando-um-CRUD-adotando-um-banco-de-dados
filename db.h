#ifndef DB_H
#define DB_H
#include <mysql/mysql.h>

MYSQL* db_conectar(void);
void   db_desconectar(MYSQL *conn);
#endif
