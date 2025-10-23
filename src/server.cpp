#include "server.h"
#include "PacketParse.h"
#include "JsonHelper.h"
#include "UserManager.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <errno.h>
#include "Email.h"
#include "thread-pool.h"

// 任务数据结构，用于向线程池传递参数
struct TaskData {
    server* srv_instance;
    int clientfd;
};

// 线程池工作函数
void worker_function(void* arg) {
    TaskData* data = static_cast<TaskData*>(arg);
    data->srv_instance->HandleCilentData(data->clientfd);
    delete data; // 释放内存
}


server::server(const char *ip, const char *port, ProcessType type, IPCManager& ipc_manager)
    : process_type_(type), ipc_manager_(ipc_manager)
{
    struct sockaddr_in server_addr;
    listenfd = socket(AF_INET,SOCK_STREAM,0);
    if(listenfd<0){
        perror("Fail to create socket");
        return ;
    }
    server_addr.sin_family = AF_INET;
	server_addr.sin_port   = htons(atoi(port));
	server_addr.sin_addr.s_addr = inet_addr(ip);
	int ret = bind(listenfd,(const struct sockaddr *)&server_addr,sizeof(server_addr));
	if(ret < 0){
		perror("Fail to bind");
		return;
	}
    epfd = epoll_create(1);
    if(epfd < 0)
    {
        perror("fail to epoll create");
        return ;
    }

    // 初始化线程池
    pool = create_thread_pool(10, 5); // max_threads = 10, min_threads = 5
    if (pool == NULL) {
        perror("Fail to create thread pool");
        // 可以在这里添加更健壮的错误处理
    }
}

server::~server()
{
    if (pool) {
        destroy_thread_pool(pool);
    }
}

void server::ListenCilentConnect(int n)
{
 int ret = listen(listenfd,n);
 if(ret<0)
 {
    perror("Fail to listen");
    return ;
 }
 struct epoll_event event;
 event.events = EPOLLIN;
 event.data.fd = listenfd;
 ret = epoll_ctl(epfd,EPOLL_CTL_ADD,listenfd,&event);
 if(ret<0)
 {
    perror("Fail to epoll");
    return ;
 }
    while(1)
    {
        struct epoll_event events[10];
        // 将epoll_wait的超时时间设置为100ms
        int n = epoll_wait(epfd, events, 10, 100);

        if(n<0){
            perror("Fail to epoll wait");
            return ;
        }
        
        for(int i =0;i<n;i++)
        {
            if(events[i].data.fd == listenfd&&events[i].events&EPOLLIN)
            HandleCilentConnect();
            else
            {
                // 创建任务并提交到线程池
                TaskData* task_data = new TaskData;
                task_data->srv_instance = this;
                task_data->clientfd = events[i].data.fd;
                requst_thread_work(pool, worker_function, task_data);
            }
        }

        // 每次循环都检查IPC消息
        HandleIPC();
    }

}



void server::HandleCilentConnect()
{
    
    int clientfd;
    struct sockaddr_in client_addr;
    socklen_t addrlen = sizeof(client_addr);
    clientfd = accept(listenfd,(struct sockaddr *)&client_addr,&addrlen);
    if(clientfd<0)
    {
        perror("Fail to accept");
        return ;
    }
    int ret = fcntl(clientfd, F_SETFL, O_NONBLOCK);
    if(ret < 0)
    {
        perror("Fail to set non-blocking");
        return;
    }
    printf("client ip  : %s\n",inet_ntoa(client_addr.sin_addr));
	printf("client port : %d\n",ntohs(client_addr.sin_port));
	
	printf("-----------------------------------------------------\n");
    struct epoll_event event;
    event.events = EPOLLIN | EPOLLET | EPOLLRDHUP;
    event.data.fd = clientfd;
    ret = epoll_ctl(epfd,EPOLL_CTL_ADD,clientfd,&event);
    if(ret<0)
    {
        perror("Fail to epoll");
		return;
    }

    // 为新连接创建解析器
    client_parsers_[clientfd] = ParsePacket();

    return ;
}

void server::HandleCilentData(int clientfd)
{
    printf("HandleCilentData called for fd: %d\n", clientfd);
    fflush(stdout);
    printf("准备接收数据...\n");
    //int clientfd = event->data.fd;
    uint8_t buffer[1024];
    int bytes = recv(clientfd, buffer, sizeof(buffer), 0);
    printf("recv返回: %d\n", bytes);
    fflush(stdout);
    if(bytes>0)
    {
        // ---- START: IPC TEST CODE ----
        if (process_type_ == PARENT_CLIENT) {
            printf("[Parent Process] Received from client, sending to child via IPC...\n");
            ipc_manager_.WriteToChild(buffer, bytes);
        }
        // ---- END: IPC TEST CODE ----

        vector<uint8_t> buf(buffer,buffer + bytes);
        printf("vector<uint8_t> buf(buffer,buffer + bytes)");
        
        // 从map中获取该客户端对应的解析器
        ParsePacket& packet = client_parsers_[clientfd];
        packet.appendData(buf);
        vector<string> result = packet.parsePacket();
        cout << "[DEBUG] parsePacket returned, result size: " << result.size() << endl;
    
        cout<<"result="<<endl;
        if(!result.empty())
        {
        for(auto& jsonStr: result)
        {
            cout << "[DEBUG] JSON to parse: " << jsonStr << endl;
            GetUserJsonHelper a;
            string usage= a.GetUserType(jsonStr);
            if(usage == "register")
            {
                RegisterRequest info;
                RegisterJsonHelper helper;
                UserManager manage;
                if(helper.Parse(jsonStr,info))
                {
                    bool ret = manage.registerUser(info);
                    Response a;
                    if(ret)
                    {
                        string resp = a.makeRegisterResponse(200,"Verification code sent");
                        ParsePacket packet;
                        vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                        send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    }
                    else
                    {
                        string resp = a.makeRegisterResponse(403, "User exists or email sending failed");
                        ParsePacket packet;
                        vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                        send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    }
                }
            }
            else if(usage == "userregisteridentify")
            {
                RegisterIdentifyRequest info;
                RegisterIdentifyJsonHelper helper;
                UserManager manage;
                if(helper.Parse(jsonStr,info))
                {
                  bool ret= manage.RegistrationVerification(info);
                  Response a;
                if(ret)
                {
                    string resp = a.makeRegisterResponse(200,"register success");
                    ParsePacket packet;
                    vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    int send_ret = send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    printf("send返回: %d\n", send_ret);
                }
                else
                {
                    string resp = a.makeRegisterResponse(403, "verification failed");
                    ParsePacket packet;
                    vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    int send_ret = send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    printf("send返回: %d\n", send_ret);
                }
                
                }
                else
                {
                    Response a;
                   string resp = a.makeRegisterResponse(404,"error");
                   ParsePacket packet;
                    vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    int send_ret = send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    printf("send返回: %d\n", send_ret);
                }
                
                
            }
            else if(usage == "logging")
            {
                LoginJsonHelper login;
                LoginRequest info;
                UserManager manage;
                if(login.Parse(jsonStr,info))
                {
                    bool ret = manage.loginUser(info);
                    Response a;
                if(ret)
                {
                    string resp = a.makeRegisterResponse(200,"login success");
                    ParsePacket packet;
                    vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    int send_ret = send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    printf("send返回: %d\n", send_ret);
                }
                else
                {
                    string resp = a.makeRegisterResponse(404,"error");
                    ParsePacket packet;
                    vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    int send_ret = send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    printf("send返回: %d\n", send_ret);
                }
                }
                else
                {
                    Response a;
                    string resp =a.makeRegisterResponse(404,"error");
                    ParsePacket packet;
                    vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    int send_ret = send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    printf("send返回: %d\n", send_ret);
                    
                }                                              
            }
            else if(usage == "forget")
            {
                ForgetRequest info;
                ForgetRequestJsonHelper helper;
                UserManager manage;
                if(helper.Parse(jsonStr,info))
                {
                    bool ret = manage.ForgotPassword(info);
                    Response a;
                    if(ret)
                    {
                        string resp = a.makeRegisterResponse(200,"Verification code sent for password reset");
                        ParsePacket packet;
                        vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                        send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    }
                    else
                    {
                        string resp = a.makeRegisterResponse(403, "User not found or email sending failed");
                        ParsePacket packet;
                        vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                        send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    }
                }
            }
            else if(usage == "useridentify") // This is now for resetting password
            {
                ForgetRequestIdenty info;
                ForgetRequestIdentyJsonHelper helper;
                UserManager manage;
                if(helper.Parse(jsonStr,info))
                {
                    bool ret = manage.ForgotPasswordIdentify(info);
                    Response a;
                    if(ret)
                    {
                        string resp = a.makeRegisterResponse(200,"Password updated successfully");
                        ParsePacket packet;
                        vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                        send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    }
                    else
                    {
                        string resp = a.makeRegisterResponse(403, "Verification code wrong or update failed");
                        ParsePacket packet;
                        vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                        send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    }
                }
            }
          
            
        }
    }
    }

    
    else if(bytes ==0)
    {
        // 客户端断开连接，清理资源
        printf("客户端 %d 断开连接\n", clientfd);
        close(clientfd);
        client_parsers_.erase(clientfd);
    }
    else
    {
        // 真正的错误
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("recv error");
            close(clientfd);
            client_parsers_.erase(clientfd);
        }
    }

    
}

void server::HandleIPC() {
    sem_t* read_sem = nullptr;//根据进程的角色来指向需要监听的信号量
    const char* process_name = "";//用来打印，打印日志识别当前指向的是哪个进程
    uint8_t ipc_buffer[1024];//用来存放从共享内存里读取的数据
    size_t bytes_read = 0;//记录实际读取的字节数

   //判断当前的角色
    if (process_type_ == PARENT_CLIENT) {
        read_sem = ipc_manager_.GetParentSemaphore();
        process_name = "Parent";
        // 使用非阻塞的 sem_trywait
        if (sem_trywait(read_sem) == 0) {
            bytes_read = ipc_manager_.ReadFromChild(ipc_buffer, sizeof(ipc_buffer) - 1);
        }//这里标明成功获取信号量，说明确实向共享内存中发了信息，接着从共享内存中读数据，返回读到了多少字节数
    } else { // CHILD_DEVICE
        read_sem = ipc_manager_.GetChildSemaphore();
        process_name = "Child";
        // 使用非阻塞的 sem_trywait
        if (sem_trywait(read_sem) == 0) {
            bytes_read = ipc_manager_.ReadFromParent(ipc_buffer, sizeof(ipc_buffer) - 1);
        }
    }
//获取信号量的接口来判断是否有信息，有就进行读
    if (bytes_read > 0) {
        ipc_buffer[bytes_read] = '\0'; // 确保是有效的C字符串
        printf("[%s Process] Received IPC message: %s\n", process_name, ipc_buffer);
        // 在这里可以添加对IPC消息的进一步处理
    }
}