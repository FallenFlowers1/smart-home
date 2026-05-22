#ifndef APPLICATION_H
#define APPLICATION_H

#include "IPCManager.h"
#include "MqttClient.h"
#include "UserManager.h"
#include "DeviceManager.h" // 包含DeviceManager
#include "sql.h"           // 包含SqlManager
#include "FaceManager.h"   // 包含FaceManager
#include "TCPServer.h"
#include "HttpServer.h"
#include "thread-pool.h"
#include <string>
#include <unistd.h> // for fork()
#include <set>
#include <mutex>

class Application {
public:
    Application();
    ~Application();

    void run();

    // --- 公共回调，由TCPServer调用 ---
    void on_client_request(int clientfd, const std::string& json_str);
    void on_client_disconnected(int clientfd);

    // --- 公共回调，由MQTT客户端调用 ---
    void on_mqtt_message(const std::string& topic, const std::string& payload);

    // --- 向所有客户端广播消息 ---
    void broadcast_to_all_clients(const std::string& json_message);

private:
    // --- 初始化与生命周期 ---
    void initialize_modules();
    void start_processes();
    void main_loop();
    void cleanup();

    // --- 线程池相关 ---
    struct AppTaskData {
        Application* app_instance;
        int clientfd;
        std::string json_str;
    };
    static void worker_function(void* arg);
    void handle_client_request_thread(int clientfd, const std::string& json_str);


    // --- 核心模块 ---
    SqlManager sql_manager_;
    IPCManager ipc_manager_;
    MqttClient mqtt_client_;
    UserManager user_manager_;
    DeviceManager device_manager_;
    TCPServer tcp_server_;
    HttpServer http_server_;
    FaceManager face_manager_;
    
    // --- 线程池 ---
    thread_pool_t* pool_;

    bool is_running_;

    // --- 客户端连接管理 ---
    std::set<int> connected_clients_;
    std::mutex clients_mutex_;
};

#endif // APPLICATION_H
