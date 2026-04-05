#ifndef _OFFOLINEMESSAGEDEFINEMODELE_H_
#define _OFFOLINEMESSAGEDEFINEMODELE_H_

#include <string>
#include <vector>
using namespace std;

class OffOlineMsgModle
{
public:
    // OffOlineMsgModle(/* args */);
    // ~OffOlineMsgModle();

    //存储用户的离线消息
    void insert(int uid,string msg);
    //删除用户的离线消息
    void remove(int uid);
    //查询用户的离线消息
    vector<string> query(int uid);

    private:
    /* data */
};



#endif