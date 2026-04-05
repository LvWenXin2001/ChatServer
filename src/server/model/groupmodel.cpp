#include "groupmodel.hpp"

#include <string.h>
#include "mysqldb.h"
// 创建群组
bool GroupModel::createGroup(Group &group)
{
    // 1、组装sql语句
    char sql[1024];
    memset(sql, 0, sizeof(sql));
    sprintf(sql, "insert into allgroup(groupname,groupdesc) values ('%s','%s')",
            group.getName().c_str(), group.getDesc().c_str());

    MySQL mysql;
    if (mysql.connect())
    {
        if (mysql.update(sql))
        {
            group.setId(mysql_insert_id(mysql.getConnection()));
            return true;
        }
    }

    return false;
}
// 加入群组
bool GroupModel::addGroup(int userid, int groupid, string role)
{
    // 1、组装sql语句
    char sql[1024];
    memset(sql, 0, sizeof(sql));
    sprintf(sql, "insert into groupuser(userid,groupid,grouprole) values (%d,%d,'%s')",
            userid, groupid, role.c_str());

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
// 查询用户所在群组
vector<Group> GroupModel::queryGroups(int userid)
{
    /**
     * 1．先根据userid在groupuser表中查询出该用户所属的群组信息
     * 2．在根据群组信息，查询属于该群组的所有用户的userid，并且和user表进行多表联合查询，查出用户的详细信息
     */

    // 1、组装sql语句
    char sql[1024];
    memset(sql, 0, sizeof(sql));
    sprintf(sql, "slelct a.id,a.groupname,a.groupdesc from allgroup a inner join "
                 "groupuser g on a.id = g.groupid where g.userid = %d",
            userid);

    vector<Group> groupVec;
    MySQL mysql;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res)) != nullptr)
            {
                /* code */
                Group group;
                group.setId(atoi(row[0]));
                group.setName(row[1]);
                group.setDesc(row[2]);
                groupVec.push_back(std::move(group));
            }
            mysql_free_result(res);
        }

        //  查询组群的用户信息
        for (Group &group : groupVec)
        {
            // memset(sql, 0, sizeof(sql));
            sprintf(sql, "slelct u.id,u.name,u.state,g.grouprole from user u inner join "
                         "groupuser g on u.id = g.userid where u.id = %d",
                    group.getId());

            MYSQL_RES *res = mysql.query(sql);
            if (res != nullptr)
            {
                MYSQL_ROW row;
                while ((row = mysql_fetch_row(res)) != nullptr)
                {
                    /* code */
                    GroupUser user;
                    user.setId(atoi(row[0]));
                    user.setName(row[1]);
                    user.setState(row[2]);
                    user.setRole(row[3]);
                    group.getUsers().push_back(user);
                }
                mysql_free_result(res);
            }
        }
    }

    return groupVec;

}
// 根据指定的groupid查询群组用户id列表，除userid自己，主要用户群聊业务给群组其它成员群发消息
vector<int> GroupModel::queryGroupUsers(int userid, int groupid)
{
    char sql[1024];
    memset(sql, 0, sizeof(sql));
    sprintf(sql, "select userid from groupuser where groupid = %d and userid != %d", groupid,userid);

    MySQL mysql;
    vector<int> idVec;
    if (mysql.connect())
    {
        MYSQL_RES *res = mysql.query(sql);
        if (res != nullptr)
        {
            MYSQL_ROW row ;
            while ((row= mysql_fetch_row(res)) != nullptr)
            {
                idVec.push_back(atoi(row[0]));
                
            }
            mysql_free_result(res);
        }
    }

    return idVec;
}