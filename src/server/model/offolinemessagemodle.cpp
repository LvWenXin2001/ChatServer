#include "offolinemessagemodle.hpp"

#include "mysqldb.h"
#include <stdlib.h>
#include <string.h>

// 存储用户的离线消息
void OffOlineMsgModle::insert(int uid, string msg)
{
    // 1、组装sql语句
    char sql[1024];
    memset(sql, 0, sizeof(sql));
    sprintf(sql, "insert into offlinemessage(user_id,message) values (%d,'%s')",uid,msg.c_str());

    MySQL mysql;
    if (mysql.connect())
    {
        mysql.update(sql);
    }
}
// 删除用户的离线消息
void OffOlineMsgModle::remove(int uid)
{
     char sql[1024];
    memset(sql, 0, sizeof(sql));
    sprintf(sql, "delete from offlinemessage where user_id = %d",uid);

    MySQL mysql;
    if (mysql.connect())
    {
        mysql.update(sql);
    }
}
// 查询用户的离线消息
vector<string> OffOlineMsgModle::query(int uid)
{
    vector<string> vec;

    char sql[1024];
    memset(sql, 0, sizeof(sql));
    sprintf(sql, "select message from offlinemessage where user_id = %d", uid);

    MySQL mysql;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row ;
            if ((row = mysql_fetch_row(res)) != nullptr)
            {
                vec.push_back(row[0]);   
            }
            mysql_free_result(res);
        }
    }

    return vec;
}