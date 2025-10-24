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
    : process_type_(type), ipc_manager_(ipc_manager), mqtt_client_(nullptr), user_manager_(nullptr)
{
    // ...
    // 初始化业务逻辑管理器
    user_manager_ = new UserManager();

    // 初始化线程池
    pool = create_thread_pool(10, 5); // max_threads = 10, min_threads = 5
    // ...
}

void server::setMqttClient(MqttClient* mqtt_client) {
// ...
}

server::~server()
{
    if (pool) {
        destroy_thread_pool(pool);
    }
    delete user_manager_; // 释放UserManager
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
            /*
            
            处理客户端请求：它封装了处理不同类型请求（如注册、登录、身份验证等）的通用逻辑，从而减少了代码重复。
    解析JSON数据：它接收一个JSON字符串 jsonStr，并使用传入的 helper 对象将其解析到对应的 info 数据结构中。
    调用业务逻辑：如果JSON解析成功，它会调用 UserManager 类中相应的成员函数（通过 method 参数传递）来处理业务逻辑。
    构建并发送响应：
    根据业务逻辑的返回结果 (result.code)，它会生成一个相应的 HTTP 状态码（例如，成功是 200，失败是 403 或 404）。
    然后，它将状态码和消息打包成一个响应字符串，并最终封装成二进制数据包发送回客户端。
    错误处理：如果JSON解析失败，它会直接向客户端发送一个 "Bad request" (400) 错误响应
            */
            auto handle_request = [&](auto& info, auto& helper, auto method) {
                if (helper.Parse(jsonStr, info)) {
                    ServiceResult result = (user_manager_->*method)(info);
                    
                    int httpStatusCode = 500; // Default to internal server error
                    if (result.code == ServiceCode::Success) {
                        httpStatusCode = 200;
                    } else if (result.code == ServiceCode::AlreadyExists || result.code == ServiceCode::InvalidInput || result.code == ServiceCode::InvalidCredentials) {
                        httpStatusCode = 403;
                    } else if (result.code == ServiceCode::NotFound) {
                        httpStatusCode = 404;
                    }

                    Response response_maker;
                    string resp = response_maker.makeRegisterResponse(httpStatusCode, result.message);
                    ParsePacket packet;
                    vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                } else {
                    // JSON解析失败
                    Response response_maker;
                    string resp = response_maker.makeRegisterResponse(400, "Bad request: Invalid JSON format.");
                    ParsePacket packet;
                    vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                }
            };

            if(usage == "register")
            {
                RegisterRequest info;
                RegisterJsonHelper helper;
                handle_request(info, helper, &UserManager::registerUser);
            }
            else if(usage == "userregisteridentify")
            {
                RegisterIdentifyRequest info;
                RegisterIdentifyJsonHelper helper;
                handle_request(info, helper, &UserManager::RegistrationVerification);
            }
            else if(usage == "logging")
            {
                LoginRequest info;
                LoginJsonHelper helper;
                handle_request(info, helper, &UserManager::loginUser);
            }
            else if(usage == "forget")
            {
                ForgetRequest info;
                ForgetRequestJsonHelper helper;
                handle_request(info, helper, &UserManager::ForgotPassword);
            }
            else if(usage == "useridentify") // This is now for resetting password
            {
                ForgetRequestIdenty info;
                ForgetRequestIdentyJsonHelper helper;
                handle_request(info, helper, &UserManager::ForgotPasswordIdentify);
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