#ifndef _FRIENDMODEL_H_
#define _FRIENDMODEL_H_

#include "user.hpp"
#include <vector>
// 维护好友信息 操作接口
class FriendModel
{
public:
    //添加好友
    void insert(int userid,int friendid);

    //返回用户好友列表 friendid
    vector<User> query(int userid);

};



#endif