#ifndef _CHATSERVEICE_H_
#define _CHATSERVEICE_H_

#include <muduo/net/TcpConnection.h>
#include <unordered_map>
#include <functional>
#include <string>
#include <mutex>

#include "redisdb.hpp"

#include "json.hpp"
#include "usermodel.hpp"
#include "offolinemessagemodle.hpp"
#include "friendmodel.hpp"
#include "groupmodel.hpp"
using namespace std;
using namespace muduo;
using namespace muduo::net;
using namespace placeholders;
using json = nlohmann::json;

// 表示处理消息的事件回调方法类型
using MsgHandler = std::function<void(const TcpConnectionPtr &conn, json &js, Timestamp time)>;

// 聊天服务器业务类
class ChatService
{
public:
    // 单例对象的接口函数
    static ChatService *instance();
    // 处理登录业务
    void login(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 处理登出业务
    void logout(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 处理注册业务
    void reg(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 处理一对一聊天服务
    void oneChat(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 添加好友
    void addFriend(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 创建群组
    void createGroup(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 加入群组
    void addGroup(const TcpConnectionPtr &conn, json &js, Timestamp time);
    // 群聊天
    void groupChat(const TcpConnectionPtr &conn, json &js, Timestamp time);

    //设置上报消息回调
    void handRedisSubscribeMessage(int channel,string message);

    // 服务器异常，业务重置方法
    void reset();

    // 获取消息对应的处理器
    MsgHandler getHandler(int msgid);

    // 处理客户端异常退出
    void clientCloseException(const TcpConnectionPtr &conn);

private:
    ChatService();
    // ~ChatService();
    // static ChatService *_instance;
    // static mutex _mtx;
    // 存储消息id和其对应的业务处理方法
    unordered_map<int, MsgHandler> _msgHandlerMap;

    // 存储在线用户的连接信息
    unordered_map<int, TcpConnectionPtr> _userConnMap;
    // 定义互斥锁保证 _userConnMap的线程安全
    mutex _connMtx;

    //redis操作对象
    RedisDB _redis;

    // 数据操作类对象
    UserModel _userModel;

    OffOlineMsgModle _offLineMsgModel;

    FriendModel _friendModel;

    GroupModel _groupModel;
};

#endif