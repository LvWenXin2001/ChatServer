#include "chatservice.hpp"
#include "public.hpp"
#include <muduo/base/Logging.h>
#include <vector>
#include <map>
using namespace std;
using namespace muduo;

// ChatService* ChatService::_instance = nullptr;
// mutex ChatService::_mtx;

// 单例对象的接口函数
ChatService *ChatService::instance()
{
    static ChatService service;
    return &service;
}

// 注册消息以及对应的Handler回调操作
ChatService::ChatService(/* args */)
{
    _msgHandlerMap.insert({LOGIN_MSG, std::bind(&ChatService::login, this, _1, _2, _3)});
    _msgHandlerMap.insert({LOGINOUT_MSG, std::bind(&ChatService::logout, this, _1, _2, _3)});
    _msgHandlerMap.insert({REG_MSG, std::bind(&ChatService::reg, this, _1, _2, _3)});
    _msgHandlerMap.insert({ONE_CHAT_MSG, std::bind(&ChatService::oneChat, this, _1, _2, _3)});
    _msgHandlerMap.insert({ADD_FRIEND_MSG, std::bind(&ChatService::addFriend, this, _1, _2, _3)});

    // 群组业务
    _msgHandlerMap.insert({CREATE_GROUP_MSG, std::bind(&ChatService::createGroup, this, _1, _2, _3)});
    _msgHandlerMap.insert({ADD_GROUP_MSG, std::bind(&ChatService::addGroup, this, _1, _2, _3)});
    _msgHandlerMap.insert({GROUP_CHAT_MSG, std::bind(&ChatService::groupChat, this, _1, _2, _3)});

    if (_redis.connect())
    {
        // 设置上报消息回调
        _redis.init_notify_handler(std::bind(&ChatService::handRedisSubscribeMessage, this, _1, _2));
    }
}

// 处理登录业务
void ChatService::login(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    LOG_INFO << " do login service!!!";

    int id = js["id"].get<int>();
    string pwd = js["password"];

    User user = _userModel.query(id);
    json response;
    if ((user.getId() != -1 && user.getId() == id) && user.getPassword() == pwd)
    {

        if (user.getState() == "online")
        {
            // 该用户已经登录，不允许重复登录
            LOG_INFO << " do login redo!!!";
            response["errno"] = 2;
            response["errmsg"] = "该账号已经登录，请重新输入新账号";
            response["msgid"] = LOGIN_MSG_ACK;
        }
        else
        {
            // 记录用户连接信息
            { // 加到括号 限定临界区
                lock_guard<mutex> lock(_connMtx);
                _userConnMap.insert({user.getId(), conn});
            }

            // id用户登陆成功，向redis订阅 channel => id;
            _redis.subscribe(id);

            // 登录成功 更新用户状态信息
            // json response;
            LOG_INFO << " do login success!!!";
            user.setState("online");
            _userModel.updateState(user);

            response["id"] = user.getId();
            response["name"] = user.getName();
            response["errno"] = 0;
            response["errmsg"] = "NULL";
            response["msgid"] = LOGIN_MSG_ACK;

            // 查询用户是否有离线消息
            vector<string> vec = _offLineMsgModel.query(id);
            if (/*vec.size() > 0*/ !vec.empty())
            {
                response["offlinemsg"] = vec;

                // 删除已经获取的离线消息
                _offLineMsgModel.remove(id);
            }

            // 查询用户好友列表 并返回
            vector<User> userVec = _friendModel.query(id);
            if (!userVec.empty())
            {
                vector<string> vecFri;
                // vector<json> vecFri;
                for (User &user : userVec)
                {
                    json js;
                    js["id"] = user.getId();
                    js["name"] = user.getName();
                    js["state"] = user.getState();

                    vecFri.push_back(js.dump());
                }

                response["friends"] = vecFri;
            }

            // 查询用户的群组信息
            vector<Group> groupUserVec = _groupModel.queryGroups(id);
            if (!groupUserVec.empty())
            {

                vector<string> groupV;
                for (Group &group : groupUserVec)
                {
                    json grpjson;
                    grpjson["id"] = group.getId();
                    grpjson["groupname"] = group.getName();
                    grpjson["groupdesc"] = group.getDesc();

                    vector<string> userV;

                    for (GroupUser &user : group.getUsers())
                    {

                        json js;
                        js["id"] = user.getId();
                        js["name"] = user.getName();
                        js["state"] = user.getState();
                        js["role"] = user.getRole();
                        userV.push_back(js.dump());
                    }
                    grpjson["users"] = userV;
                    groupV.push_back(grpjson.dump());
                }

                response["groups"] = groupV;
            }

            // conn->send(response.dump());
        }
    }
    else
    {
        // 登录失败 用户账号或者密码错误
        // json response;
        // response["id"] = user.getId();
        // response["name"] = user.getName();
        LOG_INFO << " do login failed!!!";
        response["errno"] = 0;
        response["errmsg"] = "用户名或者秘密错误";
        response["msgid"] = LOGIN_MSG_ACK;
        // conn->send(response.dump());
    }
    conn->send(response.dump());
}

// 处理登出业务
void ChatService::logout(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userId = js["id"].get<int>();
    {
        lock_guard<mutex> lock(_connMtx);
        auto it = _userConnMap.find(userId);
        if (it != _userConnMap.end())
        {
            _userConnMap.erase(it);
        }
    }

    // 用户注销就相当于下线 取消redis订阅通道
    _redis.unsubscribe(userId);

    // 更新用户状态
    User user(userId, "", "", "offline");
    bool state = _userModel.updateState(user);
    if (state)
    {
        LOG_INFO << user.getId() << "user logout update state offline!!!";
    }
}

// 处理注册业务
void ChatService::reg(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    LOG_INFO << " do reg service!!!";
    string name = js["name"];
    string pwd = js["password"];

    User user;
    user.setName(name);
    user.setPassword(pwd);

    bool state = _userModel.insert(user);

    json response;
    if (state)
    {
        // 注册成功
        // json response;
        response["id"] = user.getId();
        response["errno"] = 0;
        response["errmsg"] = "0";
        response["msgid"] = REG_MSG_ACK;
        // conn->send(response.dump());
    }
    else
    { // 注册失败
        // json response;
        // response["id"] = user.getId();    //失败没有字段 id返回值
        response["errno"] = 1;
        response["errmsg"] = 1;
        response["msgid"] = REG_MSG_ACK;
        // conn->send(response.dump());
    }
    conn->send(response.dump());
}
// 处理一对一聊天服务
void ChatService::oneChat(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int toid = js["toid"].get<int>();
    {
        lock_guard<mutex> lock(_connMtx);
        auto it = _userConnMap.find(toid);
        if (it != _userConnMap.end())
        {
            // toid在线转发 服务器主动推送消息给toid用户
            it->second->send(js.dump());
            return;
        }
    }

    // 查询toid是否在线  可能在不同服务器上所以先查询在线状态。
    User user = _userModel.query(toid);
    if (user.getState() == "online")
    {
        _redis.publish(toid, js.dump());
        return;
    }

    // toid不在线，存储离线消息
    _offLineMsgModel.insert(toid, js.dump());
}

// 添加好友 msgid id friendid
void ChatService::addFriend(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userid = js["id"].get<int>();
    int friendid = js["friendid"].get<int>();

    // 添加好友信息
    _friendModel.insert(userid, friendid);
}

// 创建群组
void ChatService::createGroup(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userid = js["id"].get<int>();
    Group group;
    group.setName(js["groupname"]);
    group.setDesc(js["groupdesc"]);
    // 存储新创建的群组信息
    if (_groupModel.createGroup(group) && group.getId() != -1)
    {
        // 存储群组创建人信息
        _groupModel.addGroup(userid, group.getId(), "creator");
    }
}
// 加入群组
void ChatService::addGroup(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userid = js["id"].get<int>();
    int groupid = js["groupid"].get<int>();
    _groupModel.addGroup(userid, groupid, "normal");
}
// 群聊天
void ChatService::groupChat(const TcpConnectionPtr &conn, json &js, Timestamp time)
{
    int userid = js["id"].get<int>();
    int groupid = js["groupid"].get<int>();
    vector<int> useridVec = _groupModel.queryGroupUsers(userid, groupid);

    lock_guard<mutex> lock(_connMtx);
    for (int id : useridVec)
    {
        auto it = _userConnMap.find(id);
        if (it != _userConnMap.end())
        {
            // 在线转发消息
            it->second->send(js.dump());
        }
        else
        {
            // 查询toid是否在线  可能在不同服务器上所以先查询在线状态。
            User user = _userModel.query(id);
            if (user.getState() == "online")
            {
                _redis.publish(userid, js.dump());
            }
            else
            {
                // 不在线 存储离线群消息
                _offLineMsgModel.insert(id, js.dump());
            }
        }
    }
}

void ChatService::reset()
{
    _userModel.resetState();
}

// 获取消息对应的处理器
MsgHandler ChatService::getHandler(int msgid)
{
    // 记录错误日志，msgid没有对应的事件处理回调
    auto it = _msgHandlerMap.find(msgid);
    if (it == _msgHandlerMap.end())
    {
        // 返回一个默认的处理器，空操作
        return [=](const TcpConnectionPtr &conn, json &js, Timestamp time)
        {
            LOG_ERROR << "msgid: " << msgid << " can not find handler!";
        };
    }
    else
    {
        // return _msgHandlerMap[msgid];
        return it->second;
    }
}

// 处理客户端异常退出
void ChatService::clientCloseException(const TcpConnectionPtr &conn)
{
    User user;
    {
        lock_guard<mutex> lock(_connMtx);

        for (unordered_map<int, TcpConnectionPtr>::iterator it = _userConnMap.begin();
             it != _userConnMap.end(); it++)
        {
            if (it->second == conn)
            {
                user.setId(it->first);
                _userConnMap.erase(it);
                LOG_ERROR << user.getId() << " excetion quit!!!";
                break;
            }
        }
    }

    // 异常退出就相当于下线 取消redis订阅通道
    _redis.unsubscribe(user.getId());

    // 更新用户状态
    if (user.getId() != -1)
    {
        user.setState("offline");
        bool state = _userModel.updateState(user);
        if (state)
        {
            LOG_INFO << user.getId() << "client exception exit update state offline!!!";
        }
    }
}

// 设置上报消息回调
void ChatService::handRedisSubscribeMessage(int channel, string message)
{
    // json js = json::parse(message.c_str());
    lock_guard<mutex> lock(_connMtx);
    auto it = _userConnMap.find(channel);

    if (it != _userConnMap.end())
    {
        it->second->send(message);
        return;
    }

    // 不在线 存储离线群消息
    _offLineMsgModel.insert(channel, message);
}