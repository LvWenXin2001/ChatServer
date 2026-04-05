#include "redisdb.hpp"
#include <iostream>
using namespace std;

static const char ip[128] = {"127.0.0.1"};
static const int port = 6379;

RedisDB::RedisDB(/* args */)
    : _publish_context(nullptr)
    , _subcribe_context(nullptr)
{

}
RedisDB::~RedisDB()
{
    if(this->_publish_context != nullptr){
        redisFree(_publish_context);
        _publish_context = nullptr;
    }
    if(this->_subcribe_context != nullptr){
        redisFree(_subcribe_context);
        _subcribe_context = nullptr;
    }
}

// 连接redis服务器
bool RedisDB::connect()
{
    _publish_context = redisConnect(ip, port);

    if (nullptr == _publish_context)
    {
        cerr << " connect redis failed!" << endl;
        return false;
    }

    _subcribe_context = redisConnect(ip, port);

    if (nullptr == _subcribe_context)
    {
        cerr << " connect redis failed!" << endl;
        return false;
    }

    thread t([&]() // 在单独的线程中,监听通道上的事件,有消息给业务层上报
             { observer_channel_message(); });

    t.detach();

    cout << " connect redis-server success!" << endl;
    return true;
}

// 向redis指定的通道channel发布消息
bool RedisDB::publish(int channel, string message)
{
    redisReply *reply = (redisReply *)redisCommand(this->_publish_context, "PUBLIST %d %s", channel, message.c_str());
    if (nullptr == reply)
    {
        cerr << " publish redis command failed!" << endl;
        return false;
    }
    cout << " publish redis command failed!" << endl;
    freeReplyObject(reply);
    return true;
}

// 向redis指定的通道subscribe订阅消息
bool RedisDB::subscribe(int channel)
{
    // SUBSCRIBE命令本身会造成线程阻塞等待通道里面发生消息，这里只做订阅通道，不接收通道消息
    // 通道消息的接收专门在observer_channel_message函数中的独立线程中进行
    // 只负责发送命令，不阻塞接收redisserver响应消息，否则和notifyMsg线程抢占响应资源
    if (REDIS_ERR == redisAppendCommand(this->_subcribe_context, "SUBSCRIBE %d", channel))
    {
        cerr << "subscribe redis command failed!" << endl;
        return false;
    }
    // redisBufferWrite可以循环发送缓冲区，直到缓冲区数据发送完毕（done被置为1）
    int done = 0;
    while (!done)
    {
        if (REDIS_ERR == redisBufferWrite(this->_subcribe_context, &done))
        {
            cerr << "subscribe command failed!" << endl;
            return false;
        }
    }
    // redisGetReply

    return true;
}

// 向redis指定的通道unsubscribe取消订阅消息
bool RedisDB::unsubscribe(int channel)
{
    if (REDIS_ERR == redisAppendCommand(this->_subcribe_context, "UNSUBSCRIBE %d", channel))
    {
        cerr << "unsubscribe redis command failed!" << endl;
        return false;
    }
    // redisBufferWrite可以循环发送缓冲区，直到缓冲区数据发送完毕（done被置为1）
    int done = 0;
    while (!done)
    {
        if (REDIS_ERR == redisBufferWrite(this->_subcribe_context, &done))
        {
            cerr << "unsubscribe command failed!" << endl;
            return false;
        }
    }
    // redisGetReply

    return true;
}

// 在独立线程中接收订阅通道中的消息
void RedisDB::observer_channel_message()
{
    redisReply *reply = nullptr;
    while (REDIS_OK == redisGetReply(this->_subcribe_context, (void **)&reply))
    {
        // 订阅收到的消息是一个带三元素的数组
        if (reply != nullptr && reply->element[2] != nullptr && reply->element[2]->str != nullptr)
        {
            // 给业务层上报通道上发生的消息
            _notify_message_handler(atoi(reply->element[1]->str), reply->element[2]->str);
        }

        freeReplyObject(reply);
    }
    cerr << ">>>>>>>>>>>>>>>>>> observer_channel_message failed <<<<<<<<<<<<<<<<<<<<<<" << endl;
}

// 初始化向业务层上报通道消息的回调对象
void RedisDB::init_notify_handler(function<void(int, string)> fn)
{
    this->_notify_message_handler = fn;
}