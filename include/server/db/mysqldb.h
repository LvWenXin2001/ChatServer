#ifndef _MYSQL_DB_H_
#define _MYSQL_DB_H_

#include <mysql/mysql.h>
#include <string>
using namespace std;


class MySQL
{
public:
    MySQL(/* args */);
    ~MySQL();
    //连接
    bool connect();
    //更新
    bool update(string sql);
    //查询
    MYSQL_RES* query(string sql);
    //获取连接
    MYSQL* getConnection();
private:
    /* data */
    MYSQL *_conn;
};

#endif