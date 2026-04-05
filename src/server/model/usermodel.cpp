#include "usermodel.hpp" // Make sure usermodel.hpp exists in the same directory as this .cpp file

#include "mysqldb.h"
#include <stdlib.h>
#include <string.h>

bool UserModel::insert(User &user)
{

    // 1、组装sql语句
    char sql[1024];
    memset(sql, 0, sizeof(sql));
    sprintf(sql, "insert into user(name,password,state) values ('%s','%s','%s')",
            user.getName().c_str(), user.getPassword().c_str(), user.getState().c_str());

    MySQL mysql;
    if (mysql.connect())
    {
        if (mysql.update(sql))
        {
            user.setId(mysql_insert_id(mysql.getConnection()));
            return true;
        }
    }

    return false;
}

User UserModel::query(int id)
{
    char sql[1024];
    memset(sql, 0, sizeof(sql));
    sprintf(sql, "select * from user where id = %d", id);

    MySQL mysql;
    User user;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row != nullptr)
            {
                user.setId(atoi(row[0]));
                user.setName(row[1]);
                user.setPassword(row[2]);
                user.setState(row[3]);

                mysql_free_result(res);
            }
        }
    }

    return user;
}

bool UserModel::updateState(User &user){
    // 1、组装sql语句
    char sql[1024];
    memset(sql, 0, sizeof(sql));
    sprintf(sql, "update user set state = '%s' where id = %d",
            user.getState().c_str(),user.getId());

    MySQL mysql;
    if (mysql.connect())
    {
        if (mysql.update(sql))
        {
            return true;
        }
    }
    return false;
}

void UserModel::resetState(){
    // 1、组装sql语句
    char sql[1024];
    memset(sql, 0, sizeof(sql));
    strcpy(sql,"update user set state = 'offline' where state = 'online'");

    MySQL mysql;
    if (mysql.connect())
    {
        mysql.update(sql);
    }
    return;
}
