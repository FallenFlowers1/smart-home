#include "Application.h"
#include "JsonHelper.h"
#include "PacketParse.h"
#include <iostream>
#include <sys/socket.h> // For send()

using json = nlohmann::json;

Application::Application()
    : sql_manager_(), // 默认构造
      mqtt_client_("smart_home_server", this), // 将 this 指针传递给 MqttClient
      user_manager_(&sql_manager_),
      device_manager_(&sql_manager_, &mqtt_client_),
      tcp_server_(this),
      pool_(nullptr),
      is_running_(false)
{
}

Application::~Application() {
    cleanup();
}

void Application::run() {

    initialize_modules();
    /*
    初始化ipc ，mqtt，创建线程池,将运行标志设为true 
    */
    start_processes();
    // The main loop is now inside TCPServer or a dedicated child process loop
    //执行阶段，用fork创建进程
}

void Application::initialize_modules() {
    std::cout << "Initializing application modules..." << std::endl;

    // 初始化数据库
    if (!sql_manager_.Init("127.0.0.1", "root", "123456", "smart_home")) {
        std::cerr << "FATAL: Failed to initialize SqlManager." << std::endl;
        exit(1);
    }

    // 初始化IPC
    if (!ipc_manager_.Init()) {
        std::cerr << "FATAL: Failed to initialize IPC Manager." << std::endl;
        exit(1);
    }

    // 初始化并连接MQTT
    if (!mqtt_client_.connect("127.0.0.1", 1883)) {
        std::cerr << "WARNING: Failed to connect to MQTT broker." << std::endl;
    } else {
        // 订阅设备发现主题
        mqtt_client_.subscribe("smarthome/discovery/announce");
    }
    mqtt_client_.loop_start();

    // 初始化线程池
    pool_ = create_thread_pool(10, 5);
    if (pool_ == NULL) {
        perror("FATAL: Fail to create thread pool");
        exit(1);
    }

    is_running_ = true;
    std::cout << "Modules initialized." << std::endl;
}
//
void Application::start_processes() {
    pid_t pid = fork();

    if (pid < 0) {
        perror("FATAL: fork failed");
        exit(1);
    }

    if (pid == 0) {
        // --- 子进程: 未来可以专门处理设备通信 ---
        std::cout << "[Child Process] Started. Waiting for IPC messages." << std::endl;
        // You can implement a loop here to handle IPC messages from the parent
        while (is_running_) { 
            // Example: check for IPC messages
            sleep(1); 
        }
        exit(0);
    } else {
        // --- 父进程: 启动TCP服务器处理客户端App请求 ---
        std::cout << "[Parent Process] Started. Initializing TCP server." << std::endl;
        if (!tcp_server_.init("0.0.0.0", "8888")) {
            std::cerr << "FATAL: Failed to initialize TCP Server." << std::endl;
            exit(1);
        }
        // start_listening会阻塞，成为父进程的主循环
        tcp_server_.start_listening(10); 
    }
}

// 线程池工作函数
void Application::worker_function(void* arg) {
    AppTaskData* data = static_cast<AppTaskData*>(arg);
    // 直接在工作线程中处理，而不是再次调用 on_client_request
    data->app_instance->handle_client_request_thread(data->clientfd, data->json_str);
    delete data;
}

// 由TCPServer回调，在IO线程中执行
void Application::on_client_request(int clientfd, const std::string& json_str) {
    // 将任务派发到线程池中处理，避免阻塞IO线程
    AppTaskData* task_data = new AppTaskData;
    task_data->app_instance = this;
    task_data->clientfd = clientfd;
    task_data->json_str = json_str;
    requst_thread_work(pool_, worker_function, task_data);
}

// 在线程池中执行
void Application::handle_client_request_thread(int clientfd, const std::string& json_str) {
    std::cout << "[Thread Pool] Handling request for fd " << clientfd << ": " << json_str << std::endl;

    try {
        GetUserJsonHelper a;
        std::string usage = a.GetUserType(json_str);

        // --- 用户管理相关请求 ---
        if (usage == "register" || usage == "userregisteridentify" || usage == "logging" || usage == "forget" || usage == "useridentify") {
            auto handle_request = [&](auto& info, auto& helper, auto method) {
                if (helper.Parse(json_str, info)) {
                    ServiceResult result = (user_manager_.*method)(info);
                    
                    int httpStatusCode = 500; // Default
                    if (result.code == ServiceCode::Success) httpStatusCode = 200;
                    else if (result.code == ServiceCode::AlreadyExists || result.code == ServiceCode::InvalidInput || result.code == ServiceCode::InvalidCredentials) httpStatusCode = 403;
                    else if (result.code == ServiceCode::NotFound) httpStatusCode = 404;

                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(httpStatusCode, result.message);
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                } else {
                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(400, "Bad request: Invalid JSON format.");
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                }
            };

            if (usage == "register") {
                RegisterRequest info;
                RegisterJsonHelper helper;
                handle_request(info, helper, &UserManager::registerUser);
            } else if (usage == "userregisteridentify") {
                RegisterIdentifyRequest info;
                RegisterIdentifyJsonHelper helper;
                handle_request(info, helper, &UserManager::RegistrationVerification);
            } else if (usage == "logging") {
                LoginRequest info;
                LoginJsonHelper helper;
                handle_request(info, helper, &UserManager::loginUser);
            } else if (usage == "forget") {
                ForgetRequest info;
                ForgetRequestJsonHelper helper;
                handle_request(info, helper, &UserManager::ForgotPassword);
            } else if (usage == "useridentify") {
                ForgetRequestIdenty info;
                ForgetRequestIdentyJsonHelper helper;
                handle_request(info, helper, &UserManager::ForgotPasswordIdentify);
            }
        }
        // --- 设备管理相关请求 ---
        else if (usage == "scan_devices") {
            std::cout << "[Request] Scan for unbound devices" << std::endl;
            std::string device_list_json = device_manager_.getUnboundDevicesAsJson();
            
            // 直接构建响应，不通过 makeRegisterResponse
            json response_json;
            response_json["usage"] = "scan_devices_response";
            response_json["devices"] = json::parse(device_list_json); // 解析字符串以嵌入为JSON对象

            Response response_maker;
            std::string resp = response_maker.makeResponse(200, response_json.dump());
            ParsePacket packet;
            std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
            send(clientfd, sendPacket.data(), sendPacket.size(), 0);

        } else if (usage == "bind_device") {
            auto j = json::parse(json_str);
            std::string deviceId = j.at("deviceid").get<std::string>();
            std::string deviceName = j.at("devicename").get<std::string>();
            std::string deviceType = j.at("devicetype").get<std::string>();
            int roomId = j.at("roomid").get<int>();

            std::cout << "[Request] Bind device " << deviceId << " to room " << roomId << std::endl;

            bool success = device_manager_.bindDevice(deviceId, deviceName, deviceType, roomId);

            int httpStatusCode = success ? 200 : 500;
            std::string message = success ? "Device bound successfully." : "Failed to bind device.";
            
            Response response_maker;
            std::string resp = response_maker.makeRegisterResponse(httpStatusCode, message);
            ParsePacket packet;
            std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
            send(clientfd, sendPacket.data(), sendPacket.size(), 0);
        }
    } catch (const std::exception& e) {
        std::cerr << "Error handling client request: " << e.what() << std::endl;
        Response response_maker;
        std::string resp = response_maker.makeRegisterResponse(400, "Bad request: Invalid JSON or missing fields.");
        ParsePacket packet;
        std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
        send(clientfd, sendPacket.data(), sendPacket.size(), 0);
    }
}

// --- 新增的MQTT消息回调实现 ---
void Application::on_mqtt_message(const std::string& topic, const std::string& payload) {
    std::cout << "[MQTT] Received message on topic: " << topic << std::endl;
    if (topic == "smarthome/discovery/announce") {
        device_manager_.handleDeviceAnnouncement(payload);
    }
    // 未来可以添加更多的主题处理
}

void Application::on_client_disconnected(int clientfd) {
    std::cout << "Application layer notified of client " << clientfd << " disconnection." << std::endl;
    // 未来可以在这里处理一些清理工作，比如用户登出状态更新等
}

void Application::cleanup() {
    if (!is_running_) return;

    std::cout << "Shutting down application..." << std::endl;
    is_running_ = false;
    
    if (pool_) {
        destroy_thread_pool(pool_);
        pool_ = nullptr;
    }
    
    mqtt_client_.loop_stop();
    ipc_manager_.Shutdown();

    std::cout << "Cleanup complete." << std::endl;
}
