#include "mysqldb.h"

#include <muduo/base/Logging.h>
using namespace muduo;

static string server = "127.0.0.1";
static string user = "root";
static string password = "Lwx@010408";
static string dbname = "chat";

MySQL::MySQL(/* args */)
{
    _conn = mysql_init(nullptr);
}
MySQL::~MySQL()
{
    if (_conn != nullptr)
    {
        mysql_close(_conn);
    }
}

bool MySQL::connect()
{
    MYSQL *p = mysql_real_connect(_conn, server.c_str(), user.c_str(), password.c_str(),
                                  dbname.c_str(), 3306, nullptr, 0);
    if (p != nullptr)
    {
        // C和C++代码默认的编码字符是ASCII，如果不设置，从MySQL上拉下来的中文显示?
        mysql_query(_conn, "set names gbk");
        LOG_INFO << "mysql connect success!!!";
    }
    else
    {
        LOG_INFO << "mysql connect error!!!";
    }

    return p;
}

bool MySQL::update(string sql)
{
    if (mysql_query(_conn, sql.c_str()))
    {

        LOG_INFO << __FILE__ << " : " << __LINE__ << " : " << sql << " update failed!!!";
        return false;
    }

    return true;
}

MYSQL_RES *MySQL::query(string sql)
{
    if (mysql_query(_conn, sql.c_str()))
    {
        LOG_INFO << __FILE__ << " : " << __LINE__ << " : " << sql << " query failed!!!";
        return nullptr;
    }

    return mysql_use_result(_conn);
}

//获取连接
    MYSQL* MySQL::getConnection(){
        return _conn;
    }