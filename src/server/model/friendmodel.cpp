#include "friendmodel.hpp"

#include <string.h>
#include "mysqldb.h"

void FriendModel::insert(int userid, int friendid)
{
    // 1、组装sql语句
    char sql[1024];
    memset(sql, 0, sizeof(sql));
    sprintf(sql, "insert into friend(userid,friendid) values (%d,%d)",userid,friendid);

    MySQL mysql;
    if (mysql.connect())
    {
        mysql.update(sql);
    }
}

// 返回用户好友列表 friendid
vector<User> FriendModel::query(int userid)
{
    vector<User> vec;

    char sql[1024];
    memset(sql, 0, sizeof(sql));
    sprintf(sql, "select u.id,u.name,u.state from user u inner join friend f on u.id = f.friendid where f.userid = %d", userid);

    MySQL mysql;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row ;
            if ((row = mysql_fetch_row(res)) != nullptr)
            {
                //vec.push_back(row[0]);   
                User user;
                user.setId(atoi(row[0]));
                user.setName(row[1]);
                user.setState(row[2]);

                vec.push_back(std::move(user));
            }
            mysql_free_result(res);
        }
    }

    return vec;
}