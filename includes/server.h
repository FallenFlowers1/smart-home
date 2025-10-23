#ifndef SERVER_H
#define SERVER_H

#include "thread-pool.h"
#include "PacketParse.h"
#include "IPCManager.h" // 引入IPCManager
#include <map>
#include <sys/epoll.h>

enum ProcessType {
    PARENT_CLIENT, // 父进程，处理客户端
    CHILD_DEVICE   // 子进程，处理设备
};

class server
{
private:
    int epfd;
    int listenfd;
    std::map<int, ParsePacket> client_parsers_;
    thread_pool_t *pool;
    ProcessType process_type_;
    IPCManager& ipc_manager_; // 使用IPCManager的引用

    void HandleIPC();
public:
    void ListenCilentConnect(int n);
    // 构造函数接收IPCManager的引用
    server(const char *ip,const char *port, ProcessType type, IPCManager& ipc_manager);
    ~server();
    void HandleCilentConnect();
    void HandleCilentData(int clientfd);
};


#endif