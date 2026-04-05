#ifndef _USERMODEL_H_
#define _USERMODEL_H_

#include "user.hpp"

// user表的数据操作类
class UserModel
{
public:
    // UserModel(/* args */);
    // ~UserModel();

    //增加
    bool insert(User &user);
    //根据用户号码查询用户信息
    User query(int id);

    //更新
    bool updateState(User &user);

    //  重置用户状态
    void resetState();

    private:
    /* data */
};


#endif