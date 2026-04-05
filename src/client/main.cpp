#include <iostream>
#include <thread>
#include <string>
#include <vector>
#include <chrono>
#include <unordered_map>
#include <functional>
#include <ctime>
using namespace std;

#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "group.hpp"
#include "user.hpp"
#include "public.hpp"
#include "json.hpp"
using json = nlohmann::json;

// 记录当前系统登录的用户信息
User g_currentUser;
// 记录当前登录用户的好友列表信息
vector<User> g_currentUserFriendList;
// 记录当前登录用户的群组列表信息
vector<Group> g_currentUserGroupList;
// 显示当前登录成功用户的基本信息
void showCurrentUserData();

// 接收线程
void readTaskHandler(int clientfd);
// 获取系统时间 （聊天添加时间信息）
string getCurrentTime();

// 客户端命令函数
void hlep(int, string);
void chat(int, string);
void addfriend(int, string);
void creategroup(int, string);
void addgroup(int, string);
void groupchat(int, string);
void logout(int, string);

// 系统支持的客户端命令列表
unordered_map<string, string> commandMap = {
    {"hlep", "显示所有支持的命令,格式hlep"},
    {"chat", "一对一聊天,格式chat:friend:message"},
    {"addfriend", "添加好友,格式addfriend:friend"},
    {"creategroup", "创建群组,格式creategroup:groupname:groupdesc"},
    {"addgroup", "添加群组,格式addgroup:groupid"},
    {"groupchat", "群聊,格式groupchat:groupid:message"},
    {"logout", "注销,logout"}};

// 注册系统支持的客户端命令处理
unordered_map<string, function<void(int, string)>> commandHandlerMap =
    {
        {"hlep", hlep},
        {"chat", chat},
        {"addfriend", addfriend},
        {"creategroup", creategroup},
        {"addgroup", addgroup},
        {"groupchat", groupchat},
        {"logout", logout}};

//  聊天页面程序
void mainMenu(int clientfd);

bool isMainMenuRunning = false;

enum ClientOperation
{
    LOGIN = 1,
    REGISTER,
    QUIT,
};

// 聊天客户端程序实现，main线程用作发送线程，子线程用作接收线程
int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        cerr << "command invalid! example: ./Chatclient 127.0.0.1 6000" << endl;
        exit(-1);
    }
    // 解析通过命令行参数传递的ip和port (服务器 ip port)
    char *ip = argv[1];
    uint16_t port = atoi(argv[2]);

    // 创建client端的socket
    int clientfd = socket(AF_INET, SOCK_STREAM, 0);
    assert(clientfd != -1);
    if (clientfd == -1)
    {
        cerr << "sockt create failed" << endl;
        exit(-1);
    }

    // 填写client需要连接的server信息ip+port
    sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(port);
    server.sin_addr.s_addr = inet_addr(ip);

    // /lclient和server进行连接
    int res = connect(clientfd, (sockaddr *)&server, sizeof(sockaddr_in));
    if (res == -1)
    {
        cerr << "sockt connect server failed" << endl;
        close(clientfd);
        exit(-1);
    }

    while (true)
    {
        cout << "============================" << endl;
        cout << "input 1 => login" << endl;
        cout << "input 2 => register" << endl;
        cout << "input 3 => quit" << endl;
        cout << "============================" << endl;
        cout << "please choice:";
        int choice = 0;
        cin >> choice;
        cin.get(); // 吃掉缓冲区回车

        switch (choice)
        {
        case ClientOperation::LOGIN:
        {
            int id = 0;
            char pwd[50] = {0};
            cout << "userid:";
            cin >> id;
            cin.get();
            cout << "userpassword:";
            // cin >> pwd;
            cin.getline(pwd, 50);
            // cin.get();

            json js;
            js["msgid"] = LOGIN_MSG;
            js["id"] = id;
            js["password"] = pwd;
            string request = js.dump();
            cout << "login request: " << request << endl;

            int len = send(clientfd, request.c_str(), strlen(request.c_str()) + 1, 0);
            if (len == -1)
            {
                cerr << " send login msg error: " << request << endl;
            }
            else
            {
                char buffer[1024] = {'\0'};
                len = recv(clientfd, buffer, sizeof(buffer), 0);

                if (len == -1)
                {
                    cerr << " recv login response error: " << request << endl;
                }
                else
                {
                    cout << "login reback: " << buffer << endl;
                    string resBuf = string(buffer);

                    json responseJs = json::parse(resBuf);

                    if (0 != responseJs["errno"].get<int>())
                    {
                        cerr << responseJs["errmsg"] << endl;
                    }
                    else
                    {
                        g_currentUser.setId(responseJs["id"].get<int>()); //
                        g_currentUser.setName(responseJs["name"]);
                        if (responseJs.contains("friends"))
                        {
                            g_currentUserFriendList.clear();
                            vector<string> vec = responseJs["friends"];

                            for (string &str : vec)
                            {
                                json js = json::parse(str);
                                User user;
                                user.setId(js["id"].get<int>()); //
                                user.setName(js["name"]);        // <=user.setId(js["name"]);
                                user.setState(js["state"]);
                                g_currentUserFriendList.push_back(std::move(user));
                            }
                        }

                        if (responseJs.contains("groups"))
                        {
                            g_currentUserGroupList.clear();
                            vector<string> groupvec = responseJs["groups"];

                            for (string &groupstr : groupvec)
                            {
                                json gpjs = json::parse(groupstr);
                                Group group;
                                group.setId(gpjs["id"].get<int>()); //.get<int>()
                                group.setName(gpjs["groupname"]);
                                group.setDesc(gpjs["groupdesc"]);

                                vector<string> gpuservec = gpjs["users"];
                                for (string &userstr : gpuservec)
                                {
                                    json gpuserjs = json::parse(userstr);
                                    GroupUser user;
                                    user.setId(gpuserjs["id"].get<int>()); //.get<int>()
                                    user.setName(gpuserjs["name"]);
                                    user.setState(gpuserjs["state"]);
                                    user.setRole(gpuserjs["role"]);
                                    group.getUsers().push_back(user);
                                }

                                g_currentUserGroupList.push_back(std::move(group));
                            }
                        }

                        // 显示登录用户的基本信息
                        showCurrentUserData();

                        // 显示当前用户的离线消息 个人聊天或者群组信息
                        if (responseJs.contains("offlinemsg"))
                        {
                            vector<string> vec = responseJs["offlinemsg"];
                            for (string &str : vec)
                            {
                                json js = json::parse(str);
                                int msgType = js["msgid"].get<int>();
                                if (ONE_CHAT_MSG == msgType)
                                {
                                    /* code */
                                    cout << js["time"].get<string>() << " [" << js["id"] << "] " << js["name"].get<string>()
                                         << " said: " << js["msg"].get<string>() << endl;
                                    continue;
                                }
                                else if (GROUP_CHAT_MSG == msgType)
                                {
                                    cout << "群消息:[ " << js["groupid"].get<int>() << " ]" << js["time"].get<string>() << " [" << js["id"] << "] " << js["name"].get<string>()
                                         << " said: " << js["msg"].get<string>() << endl;
                                    continue;
                                }
                            }
                        }
                        static int readThreadNumber = 0;
                        if (readThreadNumber == 0)
                        {
                            // 登录成功，启动接收线程负责接收数据
                            std::thread readTask(readTaskHandler, clientfd);
                            readTask.detach();
                            readThreadNumber++;
                        }

                        isMainMenuRunning = true;
                        // 进入聊天主菜单页面
                        mainMenu(clientfd);
                    }
                }
            }
        }

        break;
        case ClientOperation::REGISTER:
            /* code */
            {
                char name[50] = {0};
                char pwd[50] = {0};
                cout << "name :";
                cin.getline(name, 50);
                cout << "password :";
                cin.getline(pwd, 50);

                json js;
                js["msgid"] = REG_MSG;
                js["name"] = string(name);
                js["password"] = string(pwd);
                string request = js.dump();

                cout << "register msg: " << request << endl;
                int len = send(clientfd, request.c_str(), strlen(request.c_str() + 1), 0);
                if (len == -1)
                {
                    cerr << " send reg msg error: " << request << endl;
                }
                else
                {
                    char buffer[1024];
                    memset(buffer, '\0', sizeof(buffer));
                    len = recv(clientfd, buffer, sizeof(buffer), 0);

                    if (len == -1)
                    {
                        cerr << " recv reg response error: " << request << endl;
                    }
                    else
                    {
                        json responseJs = json::parse(buffer);
                        if (0 != responseJs["errno"].get<int>())
                        {
                            cerr << name << " is already exits, register error!!!" << endl;
                        }
                        else
                        {
                            cout << name << " register success,userid is " << responseJs["id"]
                                 << " ,do not forget it !" << endl;
                        }
                    }
                }
            }
            break;
        case ClientOperation::QUIT:
            /* code */
            close(clientfd);
            exit(0);
        default:
            cerr << " invalid input " << endl;
            break;
        }
    }

    return 0;
}

// 显示当前登录成功用户的基本信息
void showCurrentUserData()
{
    cout << "================== login user ==================" << endl;
    cout << "current login user => id:" << g_currentUser.getId()
         << " name:" << g_currentUser.getName() << endl;

    cout << "------------------ friend list ------------------" << endl;
    if (!g_currentUserFriendList.empty())
    {
        for (User &user : g_currentUserFriendList)
        {
            cout << "userid :" << user.getId()
                 << " username:" << user.getName()
                 << " userstate:" << user.getState() << endl;
        }
    }

    cout << "------------------ group list ------------------" << endl;
    if (!g_currentUserGroupList.empty())
    {
        for (Group &group : g_currentUserGroupList)
        {
            cout << "groupid :" << group.getId()
                 << " groupname:" << group.getName()
                 << " groupstate:" << group.getDesc() << endl;

            for (GroupUser &user : group.getUsers())
            {
                cout << "userid :" << user.getId()
                     << " username:" << user.getName()
                     << " userstate:" << user.getState()
                     << " userrole:" << user.getRole() << endl;
            }
        }
    }
    cout << "==================== end ====================" << endl;
}

// 接收线程
void readTaskHandler(int clientfd)
{
    while (isMainMenuRunning)
    {
        char buffer[1024] = {0};
        int len = recv(clientfd, buffer, 1024, 0);
        if (-1 == len || 0 == len)
        {
            close(clientfd);
            exit(-1);
        }
        // json js = json::parse(buffer);

        // cout << g_currentUser.getName() << " 接收信息：" << js.dump() << endl;
        // 接收chatserver转发数据，反序列化生成json对象
        json js = json::parse(buffer);
        int msgType = js["msgid"].get<int>();
        if (ONE_CHAT_MSG == msgType)
        {
            /* code */
            cout << js["time"].get<string>() << " [" << js["id"] << "] " << js["name"].get<string>()
                 << " said: " << js["msg"].get<string>() << endl;
            continue;
        }
        else if (GROUP_CHAT_MSG == msgType)
        {
            cout << "群消息:[ " << js["groupid"].get<int>() << " ]" << js["time"].get<string>() << " [" << js["id"] << "] " << js["name"].get<string>()
                 << " said: " << js["msg"].get<string>() << endl;
            continue;
        }
    }

    // close(clientfd);
}
// 获取系统时间 （聊天添加时间信息）
string getCurrentTime()
{
    string sTime;

    return sTime;
}

// 客户端命令函数
void hlep(int, string)
{
    cout << " show command list>>>>" << endl;
    for (auto &p : commandMap)
    {
        cout << p.first << " : " << p.second << endl;
    }
    cout << endl;
}

void chat(int clientfd, string str)
{
    int idx = str.find(":");
    if (idx == -1)
    {
        cerr << "chat command invalid!" << endl;
        return;
    }

    int friendId = atoi(str.substr(0, idx).c_str());
    string msg = str.substr(idx + 1, str.size() - idx);

    json js;
    js["msgid"] = ONE_CHAT_MSG;
    js["id"] = g_currentUser.getId();
    js["name"] = g_currentUser.getName();
    js["toid"] = friendId;
    js["msg"] = msg;
    js["time"] = getCurrentTime();
    string buffer = js.dump();

    int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);

    if (-1 == len)
    {
        cerr << "send chat msg error ->" << buffer << endl;
    }
}

void addfriend(int clientfd, string str)
{

    int friendId = atoi(str.c_str());
    json js;
    js["msgid"] = ADD_FRIEND_MSG;
    js["id"] = g_currentUser.getId();
    js["friendid"] = friendId;
    string buffer = js.dump();

    int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);

    if (-1 == len)
    {
        cerr << "send addfriend msg error ->" << buffer << endl;
    }
}

void creategroup(int clientfd, string str)
{
    int idx = str.find(":");
    if (idx == -1)
    {
        cerr << "creategroup command invalid!" << endl;
        return;
    }

    string groupname = str.substr(0, idx).c_str();
    string groupdesc = str.substr(idx + 1, str.size() - idx);

    json js;
    js["msgid"] = CREATE_GROUP_MSG;
    js["id"] = g_currentUser.getId();
    js["groupname"] = groupname;
    js["groupdesc"] = groupdesc;
    string buffer = js.dump();

    int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);

    if (-1 == len)
    {
        cerr << "send creategroup msg error ->" << buffer << endl;
    }
}

void addgroup(int clientfd, string str)
{
    int groupId = atoi(str.c_str());
    json js;
    js["msgid"] = ADD_GROUP_MSG;
    js["id"] = g_currentUser.getId();
    js["groupid"] = groupId;
    string buffer = js.dump();

    int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);

    if (-1 == len)
    {
        cerr << "send addgroup msg error ->" << buffer << endl;
    }
}

void groupchat(int clientfd, string str)
{
    int idx = str.find(":");
    if (idx == -1)
    {
        cerr << "groupchat command invalid!" << endl;
        return;
    }

    int groupId = atoi(str.substr(0, idx).c_str());
    string msg = str.substr(idx + 1, str.size() - idx);

    json js;
    js["msgid"] = GROUP_CHAT_MSG;
    js["id"] = g_currentUser.getId();
    js["name"] = g_currentUser.getName();
    js["groupid"] = groupId;
    js["msg"] = msg;
    js["time"] = getCurrentTime();
    string buffer = js.dump();

    int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);

    if (-1 == len)
    {
        cerr << "send creategroup msg error ->" << buffer << endl;
    }
}

void logout(int clientfd, string str)
{
    json js;
    js["msgid"] = LOGINOUT_MSG;
    js["id"] = g_currentUser.getId();
    string buffer = js.dump();

    int len = send(clientfd, buffer.c_str(), strlen(buffer.c_str()) + 1, 0);

    if (-1 == len)
    {
        cerr << "send logout msg error ->" << buffer << endl;
    }
    else
    {
        isMainMenuRunning = false;
    }
}

//  主聊天页面程序
void mainMenu(int clientfd)
{
    hlep(0, "help");

    char buffer[1024] = {0};
    while (isMainMenuRunning)
    {
        cin.getline(buffer, 1024);
        string commandBuf(buffer);
        string command;
        int idx = commandBuf.find(":");
        if (idx == -1)
        {
            command = commandBuf;
        }
        else
        {
            command = commandBuf.substr(0, idx);
        }
        auto it = commandHandlerMap.find(command);

        if (it == commandHandlerMap.end())
        {
            cerr << "invalid input command!" << endl;
            continue;
        }

        it->second(clientfd, commandBuf.substr(idx + 1, commandBuf.size() - idx));
    }
}
