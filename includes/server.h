#ifndef SERVER_H
#define SERVER_H

#include "thread-pool.h"
#include "PacketParse.h"
#include "IPCManager.h" // 引入IPCManager
#include "MqttClient.h"
#include "UserManager.h"
#include <map>
#include <sys/epoll.h>

enum ProcessType {
    PARENT_CLIENT, // 父进程，处理客户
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
    IPCManager& ipc_manager_; // 
    MqttClient* mqtt_client_; // 
    UserManager* user_manager_;

    void HandleIPC();
public:
    void ListenCilentConnect(int n);
   
    server(const char *ip,const char *port, ProcessType type, IPCManager& ipc_manager);
    ~server();
    void HandleCilentConnect();
    void HandleCilentData(int clientfd);
    void setMqttClient(MqttClient* mqtt_client);
    void setUserManager(UserManager* user_manager);
};


#endif