#ifndef TCPSERVER_H
#define TCPSERVER_H

#include "PacketParse.h"
#include <map>
#include <string>
#include <vector>

// 前向声明，避免循环引用
class Application;

class TCPServer
{
public:
    // 构造函数接收一个指向应用层的指针作为回调目标
    TCPServer(Application* app);
    ~TCPServer();

    // 初始化并开始监听
    bool init(const char* ip, const char* port);
    //开始监听模式
    void start_listening(int backlog);

private:
    void handle_new_connection();
    void handle_client_data(int clientfd);
    void set_non_blocking(int fd);

    int epfd_;
    int listenfd_;
    std::map<int, ParsePacket> client_parsers_;
    Application* app_; // 指向应用层的指针
};

#endif // TCPSERVER_H
