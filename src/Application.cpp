#include "Application.h"
#include "Config.h"
#include "JsonHelper.h"
#include "PacketParse.h"
#include "ConnectionPool.h"  // 添加连接池头文件
#include <iostream>
#include <sys/socket.h> // For send()
#include <cstring>      // For strerror()
#include <cerrno>       // For errno





using json = nlohmann::json;

Application::Application()
    : sql_manager_(), // 默认构造
      mqtt_client_("smart_home_server", this), // 将 this 指针传递给 MqttClient
      user_manager_(&sql_manager_),
      device_manager_(&sql_manager_, &mqtt_client_),
      tcp_server_(this),
      face_manager_(&sql_manager_),
      pool_(nullptr),
      is_running_(false)
{
}
//在构造函数阶段，把对象分别传递给对应的部门
Application::~Application() {
    cleanup();
}
//这是函数的入口，按照启动流程 run() -> initialize_modules() -> start_processes()的流程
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
    std::cout << "正在初始化应用程序模块..." << std::endl;

    // 加载配置
    Config::load();

    // 初始化数据库连接池（替代单一连接）
    std::cout << "正在初始化数据库连接池..." << std::endl;
    auto& pool = ConnectionPool::getInstance();
    int poolSize = Config::THREAD_POOL_WORKER_COUNT + 5; // 连接池大小 = 线程数 + 额外缓冲
    if (!pool.init(Config::DB_HOST, Config::DB_USER, Config::DB_PASSWORD, Config::DB_NAME, Config::DB_PORT, poolSize)) {
        std::cerr << "致命错误：数据库连接池初始化失败" << std::endl;
        exit(1);
    }
    std::cout << "数据库连接池初始化成功，连接数：" << poolSize << std::endl;
    
    // SqlManager 不再需要单独初始化连接（将使用连接池）
    // 但保留对象以保持兼容性
    sql_manager_.Init("", "", "", "", 0); // 空调用，仅标记初始化状态

    // 初始化IPC
    if (!ipc_manager_.Init()) {
        std::cerr << "致命错误：IPC管理器初始化失败" << std::endl;
        exit(1);
    }

    // 初始化并连接MQTT
    if (!mqtt_client_.connect(Config::MQTT_HOST.c_str(), Config::MQTT_PORT)) {
        std::cerr << "警告：MQTT代理连接失败" << std::endl;
    } else {
        // 订阅设备发现主题
        mqtt_client_.subscribe("smarthome/discovery/announce");
        // 订阅设备状态上报主题（使用通配符 + 匹配所有设备ID）
        mqtt_client_.subscribe("device/+/status");
        std::cout << "已订阅设备状态主题: device/+/status" << std::endl;
    }
    mqtt_client_.loop_start();

    // 初始化人脸识别模块
    if (!face_manager_.init(Config::FACE_MODEL_PATH)) {
        std::cerr << "警告：人脸识别模块初始化失败，人脸识别功能将不可用" << std::endl;
        // 注意：这里我们不直接 exit，因为人脸识别失败不应该导致整个服务器崩溃
        // 但你可以根据需要决定是否要将它设为致命错误
    } else {
        std::cout << "人脸识别模块初始化成功" << std::endl;
    }
    
    // 初始化线程池（从配置文件读取工作线程数量）
    pool_ = create_thread_pool(Config::THREAD_POOL_WORKER_COUNT, 5);
    if (pool_ == NULL) {
        perror("致命错误：线程池创建失败");
        exit(1);
    }
    std::cout << "线程池创建成功，工作线程数：" << Config::THREAD_POOL_WORKER_COUNT << std::endl;

    is_running_ = true;
    std::cout << "模块初始化完成" << std::endl;
}
//
void Application::start_processes() {
    pid_t pid = fork();

    if (pid < 0) {
        perror("致命错误：进程创建失败");
        exit(1);
    }

    if (pid == 0) {
        // --- 子进程: 启动HTTP服务器处理人脸识别API ---
        std::cout << "[子进程] 已启动，正在初始化HTTP服务器" << std::endl;
        std::cout << "[调试] HTTP_HOST = " << Config::HTTP_HOST << std::endl;
        std::cout << "[调试] HTTP_PORT = " << Config::HTTP_PORT << std::endl;
        
        // ⚠️ 重要：在fork()后重新初始化数据库连接池
        // MySQL连接不是fork安全的，子进程必须重新建立连接池
        std::cout << "[子进程] 重新初始化数据库连接池..." << std::endl;
        auto& child_pool = ConnectionPool::getInstance();
        // 注意：需要先销毁父进程的连接，然后重新初始化
        child_pool.destroy();
        int childPoolSize = 10; // 子进程HTTP服务器用较小的连接池
        if (!child_pool.init(Config::DB_HOST, Config::DB_USER, Config::DB_PASSWORD, Config::DB_NAME, Config::DB_PORT, childPoolSize)) {
            std::cerr << "[子进程] 致命错误：数据库连接池初始化失败" << std::endl;
            exit(1);
        }
        std::cout << "[子进程] 数据库连接池初始化成功，连接数：" << childPoolSize << std::endl;
        
        // 创建SqlManager（使用连接池）
        SqlManager* child_sql_manager = new SqlManager();
        child_sql_manager->Init("", "", "", "", 0); // 标记初始化
        
        // 创建新的FaceManager，使用子进程的数据库连接
        FaceManager child_face_manager(child_sql_manager);
        if (!child_face_manager.init(Config::FACE_MODEL_PATH)) {
            std::cerr << "[子进程] 警告：人脸识别模块初始化失败" << std::endl;
        } else {
            std::cout << "[子进程] 人脸识别模块初始化成功" << std::endl;
        }
        
        // 设置HttpServer需要的管理器（使用子进程自己的连接）
        http_server_.setManagers(&child_face_manager, child_sql_manager);
        
        // 启动HTTP服务器（阻塞）
        http_server_.start(Config::HTTP_HOST.c_str(), Config::HTTP_PORT);
        
        // 清理（虽然不会执行到这里）
        delete child_sql_manager;
        exit(0);
    } else {
        // --- 父进程: 启动TCP服务器处理客户端App请求 ---
        std::cout << "[父进程] 已启动，正在初始化TCP服务器" << std::endl;
        if (!tcp_server_.init(Config::TCP_HOST.c_str(), Config::TCP_PORT.c_str())) {
            std::cerr << "致命错误：TCP服务器初始化失败" << std::endl;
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
    std::cout << "[线程池] 处理客户端请求 fd=" << clientfd << std::endl;
    std::cout << "[线程池] JSON内容: " << json_str << std::endl;

    // 添加客户端到连接列表（如果还没有）
    {
        std::lock_guard<std::mutex> lock(clients_mutex_);
        if (connected_clients_.insert(clientfd).second) {
            std::cout << "[连接管理] 新客户端 " << clientfd << " 已添加，当前连接数: " << connected_clients_.size() << std::endl;
        }
    }

    try {
        GetUserJsonHelper a;
        std::string usage = a.GetUserType(json_str);
        std::cout << "[线程池] 请求类型 usage=" << usage << std::endl;

        // --- 用户管理相关请求 ---
        if (usage == "register" || usage == "identify" || usage == "logging" || usage == "forget" || usage == "forgetchange" || 
            usage == "tokenlogin" || usage == "change" || usage == "changeidentify" || usage == "logout" || usage == "writeoff") {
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
            } else if (usage == "identify") {
                RegisterIdentifyRequest info;
                RegisterIdentifyJsonHelper helper;
                handle_request(info, helper, &UserManager::RegistrationVerification);
            } else if (usage == "tokenlogin") {
                // Token自动登录
                auto j = json::parse(json_str);
                std::string token = j.at("token").get<std::string>();
                
                int userId = -1;
                if (!sql_manager_.getUserIdByToken(token, userId)) {
                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(401, "Invalid or expired token.");
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                } else {
                    // Token有效，返回房间和设备列表
                    json rooms_and_devices = device_manager_.getRoomsAndDevicesAsJson(userId);
                    
                    // 组装响应（符合客户端期望的格式）
                    json final_response;
                    final_response["code"] = 200;
                    final_response["message"] = "Auto login successful";
                    final_response["token"] = token;
                    final_response["rooms"] = rooms_and_devices;
                    
                    std::string resp = final_response.dump();
                    std::cout << "[DEBUG] Token登录成功响应: " << resp.substr(0, 200) << "..." << std::endl;
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                }
            } else if (usage == "logging") {
                LoginRequest info;
                LoginJsonHelper helper;
                if (helper.Parse(json_str, info)) {
                    // 1. 调用 UserManager 的 loginUser
                    ServiceResult result = user_manager_.loginUser(info);

                    if (result.code == ServiceCode::Success) {
                        // 2. 登录成功，解析 UserManager 返回的 JSON 字符串中的data字段
                        auto data_obj = json::parse(result.data.dump());
                        int userId = data_obj.at("userId").get<int>();
                        std::string token = data_obj.at("token").get<std::string>();
                        
                        std::cout << "[调试] 准备获取用户 " << userId << " 的房间和设备列表" << std::endl;

                        // 3. 用 userId 调用 DeviceManager 获取房间和设备列表
                        json rooms_and_devices = device_manager_.getRoomsAndDevicesAsJson(userId);
                        
                        std::cout << "[调试] 获取到的rooms数据: " << rooms_and_devices.dump() << std::endl;

                        // 4. 组装最终的响应 JSON（符合客户端期望的格式）
                        json final_response;
                        final_response["code"] = 200;
                        final_response["message"] = "登录成功";
                        final_response["token"] = token;
                        final_response["rooms"] = rooms_and_devices;

                        // 5. 发送最终的响应
                        std::string resp = final_response.dump();
                        std::cout << "[调试] 完整的登录响应JSON: " << resp << std::endl;
                        std::cout << "[调试] JSON长度: " << resp.length() << " 字节" << std::endl;
                        
                        ParsePacket packet;
                        std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                        std::cout << "[调试] 数据包总长度: " << sendPacket.size() << " 字节" << std::endl;
                        
                        int sent = send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                        if (sent < 0) {
                            std::cerr << "[错误] 发送失败: " << strerror(errno) << std::endl;
                        } else {
                            std::cout << "[调试] 成功发送 " << sent << " 字节到客户端" << std::endl;
                        }

                    } else {
                        // 登录失败，按原来的方式返回错误信息
                        Response response_maker;
                        std::string resp = response_maker.makeRegisterResponse(403, result.message);
                        ParsePacket packet;
                        std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                        send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    }
                } else {
                    // JSON 解析失败
                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(400, "Bad request: Invalid JSON format.");
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                }
            } else if (usage == "forget") {
                std::cout << "[请求] 忘记密码 - 发送验证码" << std::endl;
                ForgetRequest info;
                ForgetRequestJsonHelper helper;
                handle_request(info, helper, &UserManager::ForgotPassword);
            } else if (usage == "forgetchange") {
                std::cout << "[请求] 忘记密码 - 验证并重置密码" << std::endl;
                std::cout << "[调试] 收到的JSON: " << json_str << std::endl;
                ForgetRequestIdenty info;
                ForgetRequestIdentyJsonHelper helper;
                handle_request(info, helper, &UserManager::ForgotPasswordIdentify);
            } else if (usage == "change") {
                std::cout << "[请求] 修改密码 - 发送验证码" << std::endl;
                // 修改密码 - 获取验证码
                ForgetRequest info;
                ForgetRequestJsonHelper helper;
                handle_request(info, helper, &UserManager::ForgotPassword);
            } else if (usage == "changeidentify") {
                std::cout << "[请求] 修改密码 - 验证并修改密码" << std::endl;
                std::cout << "[调试] 收到的JSON: " << json_str << std::endl;
                // 修改密码 - 提交修改
                ForgetRequestIdenty info;
                ForgetRequestIdentyJsonHelper helper;
                handle_request(info, helper, &UserManager::ForgotPasswordIdentify);
            } else if (usage == "logout") {
                // 退出登录
                auto j = json::parse(json_str);
                std::string token = j.at("token").get<std::string>();

                int userId = -1;
                if (!sql_manager_.getUserIdByToken(token, userId)) {
                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(401, "Invalid or expired token.");
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                } else {
                    if (!sql_manager_.clearToken(token)) {
                        Response response_maker;
                        std::string resp = response_maker.makeRegisterResponse(500, "Failed to invalidate token.");
                        ParsePacket packet;
                        std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                        send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    } else {
                        Response response_maker;
                        std::string resp = response_maker.makeRegisterResponse(200, "退出登录成功");
                        ParsePacket packet;
                        std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                        send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    }
                }
            } else if (usage == "writeoff") {
                // 注销账号
                auto j = json::parse(json_str);
                std::string token = j.at("token").get<std::string>();
                std::string username = j.at("username").get<std::string>();
                std::string password = j.at("password").get<std::string>();

                // 验证token
                int userId = -1;
                if (!sql_manager_.getUserIdByToken(token, userId)) {
                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(401, "Invalid or expired token.");
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    return;
                }

                // 验证密码（不生成新token）
                int credentialUserId = -1;
                if (!sql_manager_.queryUser(username, password, credentialUserId) || credentialUserId != userId) {
                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(403, "Password verification failed.");
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    return;
                }

                // 先使 token 失效
                if (!sql_manager_.clearToken(token)) {
                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(500, "Failed to invalidate token.");
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    return;
                }

                // 删除用户账号
                bool success = sql_manager_.deleteUser(userId);
                int httpStatusCode = success ? 200 : 500;
                std::string message = success ? "注销账号成功" : "注销账号失败";

                Response response_maker;
                std::string resp = response_maker.makeRegisterResponse(httpStatusCode, message);
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);

                if (success) {
                    {
                        std::lock_guard<std::mutex> lock(clients_mutex_);
                        connected_clients_.erase(clientfd);
                    }
                    close(clientfd);
                }
            }
        }
        // --- 设备管理相关请求 ---
        else if (usage == "devicescan") {
            std::cout << "[请求] 扫描未绑定设备" << std::endl;
            std::cout << "[调试] 收到的JSON: " << json_str << std::endl;
            
            try {
                auto j = json::parse(json_str);
                std::string token = j.at("token").get<std::string>();
                
                std::cout << "[调试] token=" << token << std::endl;
                
                // 验证token
                int userId = -1;
                if (!sql_manager_.getUserIdByToken(token, userId)) {
                    std::cout << "[错误] Token验证失败" << std::endl;
                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(401, "Invalid or expired token.");
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    return;
                }
                
                std::cout << "[调试] Token验证成功, userId=" << userId << std::endl;
                std::cout << "[调试] 正在获取未绑定设备列表..." << std::endl;
                
                std::string device_list_json = device_manager_.getUnboundDevicesAsJson();
                
                std::cout << "[调试] 设备列表JSON: " << device_list_json << std::endl;
                
                // 直接构建响应
                json response_data = json::parse(device_list_json);
                json final_response;
                final_response["code"] = 200;
                final_response["message"] = "设备扫描成功";
                final_response["data"] = response_data;
                
                std::string response_str = final_response.dump();
                std::cout << "[调试] 响应JSON: " << response_str << std::endl;
                
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(response_str, 0xBB);
                std::cout << "[调试] 发送数据包，大小: " << sendPacket.size() << " 字节" << std::endl;
                
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);
            } catch (const std::exception& e) {
                std::cout << "[异常] 设备扫描异常: " << e.what() << std::endl;
                Response response_maker;
                std::string resp = response_maker.makeRegisterResponse(400, "Bad request: Invalid JSON format.");
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);
            }

        } else if (usage == "deviceadd") {
            std::cout << "[请求] 添加/绑定设备" << std::endl;
            std::cout << "[调试] 收到的JSON: " << json_str << std::endl;
            
            try {
                auto j = json::parse(json_str);
                std::string token = j.at("token").get<std::string>();
                std::string roomname = j.at("roomname").get<std::string>();
                std::string deviceId = j.at("deviceid").get<std::string>();
                std::string deviceName = j.at("devicename").get<std::string>();
                std::string deviceType = j.at("type").get<std::string>();
                
                std::cout << "[调试] token=" << token << std::endl;
                std::cout << "[调试] roomname=" << roomname << std::endl;
                std::cout << "[调试] deviceId=" << deviceId << std::endl;
                std::cout << "[调试] deviceName=" << deviceName << std::endl;
                std::cout << "[调试] deviceType=" << deviceType << std::endl;
                
                // 验证token并获取userId
                int userId = -1;
                if (!sql_manager_.getUserIdByToken(token, userId)) {
                    std::cout << "[错误] Token验证失败" << std::endl;
                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(401, "Invalid or expired token.");
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    return;
                }
                
                std::cout << "[调试] Token验证成功, userId=" << userId << std::endl;
                
                // 根据roomname获取roomId
                int roomId = -1;
                if (!sql_manager_.getRoomIdByName(userId, roomname, roomId)) {
                    std::cout << "[错误] 房间未找到: " << roomname << std::endl;
                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(404, "Room not found.");
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    return;
                }
                
                std::cout << "[调试] 房间ID: " << roomId << std::endl;
                std::cout << "[调试] 准备绑定设备，设备ID: " << deviceId << std::endl;

                bool success = device_manager_.bindDevice(deviceId, deviceName, deviceType, roomId);

                std::cout << "[调试] 绑定设备结果: " << (success ? "成功" : "失败") << std::endl;

                int httpStatusCode = success ? 200 : 500;
                std::string message = success ? "设备添加成功" : "设备添加失败";
                
                Response response_maker;
                std::string resp = response_maker.makeRegisterResponse(httpStatusCode, message);
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);
            } catch (const std::exception& e) {
                std::cout << "[异常] 添加设备异常: " << e.what() << std::endl;
                Response response_maker;
                std::string resp = response_maker.makeRegisterResponse(400, "Bad request: Invalid JSON format.");
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);
            }

        } else if(usage == "devicecontrol"){
            std::cout << "[请求] 设备控制" << std::endl;

            // 1. 解析JSON到DeviceControlRequest结构体
            DeviceControlRequest info;
            DeviceControlJsonHelper helper;
            if (helper.Parse(json_str, info)) {
                // 2. 调用DeviceManager的核心函数
                ServiceResult result = device_manager_.controlDevice(info);

                // 3. 根据结果构建并发送响应
                int httpStatusCode = toHttpCode(result.code);
                Response response_maker;
                std::string resp = response_maker.makeRegisterResponse(httpStatusCode, result.message);
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);

            } else {
                // JSON解析失败
                Response response_maker;
                std::string resp = response_maker.makeRegisterResponse(400, "Bad request: Invalid JSON format for devicecontrol.");
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);
            }
        } else if(usage == "devicedelete"){
            std::cout << "[请求] 删除设备" << std::endl;
            auto j = json::parse(json_str);
            std::string token = j.at("token").get<std::string>();
            std::string deviceid = j.at("deviceid").get<std::string>();
            
            // 验证token并获取userId
            int userId = -1;
            if (!sql_manager_.getUserIdByToken(token, userId)) {
                Response response_maker;
                std::string resp = response_maker.makeRegisterResponse(401, "Invalid or expired token.");
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                return;
            }
            
            // 验证用户是否拥有该设备
            if (!sql_manager_.isDeviceOwnedByUser(userId, deviceid)) {
                Response response_maker;
                std::string resp = response_maker.makeRegisterResponse(403, "Permission denied or device not found.");
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                return;
            }
            
            // 删除前获取设备信息（用于后续重新加入未绑定缓存）
            DeviceInfo deviceInfo;
            sql_manager_.getDeviceInfo(deviceid, deviceInfo);

            // 删除设备
            bool success = sql_manager_.deleteDevice(deviceid);
            int httpStatusCode = success ? 200 : 500;
            std::string message = success ? "设备删除成功" : "设备删除失败";

            // 删除成功后，将设备重新加入未绑定缓存，使其可被再次扫描
            if (success) {
                device_manager_.addToUnboundCache(deviceid, deviceInfo.devicename, deviceInfo.type);
            }
            
            Response response_maker;
            std::string resp = response_maker.makeRegisterResponse(httpStatusCode, message);
            ParsePacket packet;
            std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
            send(clientfd, sendPacket.data(), sendPacket.size(), 0);
        }
        // --- 房间管理相关请求 ---
        else if(usage == "roomadd"){
            std::cout << "[请求] 添加房间" << std::endl;
            std::cout << "[调试] 收到的JSON: " << json_str << std::endl;
            
            try {
                auto j = json::parse(json_str);
                std::string token = j.at("token").get<std::string>();
                std::string roomname = j.at("roomname").get<std::string>();
                std::string type = j.at("type").get<std::string>();
                
                std::cout << "[调试] token=" << token << ", roomname=" << roomname << ", type=" << type << std::endl;
                
                // 验证token并获取userId
                int userId = -1;
                if (!sql_manager_.getUserIdByToken(token, userId)) {
                    std::cout << "[错误] Token验证失败" << std::endl;
                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(401, "Invalid or expired token.");
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    return;
                }
                
                std::cout << "[调试] Token验证成功, userId=" << userId << std::endl;
                
                // 添加房间
                bool success = sql_manager_.addRoom(userId, roomname, type);
                int httpStatusCode = success ? 200 : 500;
                std::string message = success ? "房间添加成功" : "房间添加失败";
                
                std::cout << "[调试] 添加房间结果: " << (success ? "成功" : "失败") << std::endl;
                
                Response response_maker;
                std::string resp = response_maker.makeRegisterResponse(httpStatusCode, message);
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);
            } catch (const std::exception& e) {
                std::cout << "[异常] 添加房间异常: " << e.what() << std::endl;
                Response response_maker;
                std::string resp = response_maker.makeRegisterResponse(400, "Bad request: Invalid JSON format.");
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);
            }
        } else if(usage == "roomdelete"){
            std::cout << "[请求] 删除房间" << std::endl;
            std::cout << "[调试] 收到的JSON: " << json_str << std::endl;
            
            try {
                auto j = json::parse(json_str);
                std::string token = j.at("token").get<std::string>();
                std::string roomname = j.at("roomname").get<std::string>();
                
                std::cout << "[调试] token=" << token << ", roomname=" << roomname << std::endl;
                
                // 验证token并获取userId
                int userId = -1;
                if (!sql_manager_.getUserIdByToken(token, userId)) {
                    std::cout << "[错误] Token验证失败" << std::endl;
                    Response response_maker;
                    std::string resp = response_maker.makeRegisterResponse(401, "Invalid or expired token.");
                    ParsePacket packet;
                    std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                    send(clientfd, sendPacket.data(), sendPacket.size(), 0);
                    return;
                }
                
                std::cout << "[调试] Token验证成功, userId=" << userId << std::endl;
                
                // 删除房间
                bool success = sql_manager_.deleteRoom(userId, roomname);
                int httpStatusCode = success ? 200 : 404;
                std::string message = success ? "房间删除成功" : "房间未找到或已删除";
                
                std::cout << "[调试] 删除房间结果: " << (success ? "成功" : "失败") << std::endl;
                
                Response response_maker;
                std::string resp = response_maker.makeRegisterResponse(httpStatusCode, message);
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);
            } catch (const std::exception& e) {
                std::cout << "[异常] 删除房间异常: " << e.what() << std::endl;
                Response response_maker;
                std::string resp = response_maker.makeRegisterResponse(400, "Bad request: Invalid JSON format.");
                ParsePacket packet;
                std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
                send(clientfd, sendPacket.data(), sendPacket.size(), 0);
            }
        }
        // --- 人脸识别相关请求通过HTTP接口处理（见HttpServer.cpp） ---
        else {
            std::cout << "[请求] 未知请求类型: " << usage << std::endl;
            Response response_maker;
            std::string resp = response_maker.makeRegisterResponse(400, "Unknown request type.");
            ParsePacket packet;
            std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
            send(clientfd, sendPacket.data(), sendPacket.size(), 0);
        }
        

    } catch (const std::exception& e) {
        std::cerr << "处理客户端请求出错: " << e.what() << std::endl;
        Response response_maker;
        std::string resp = response_maker.makeRegisterResponse(400, "Bad request: Invalid JSON or missing fields.");
        ParsePacket packet;
        std::vector<uint8_t> sendPacket = packet.makePacket(resp, 0xBB);
        send(clientfd, sendPacket.data(), sendPacket.size(), 0);
    }
}

// --- 新增的MQTT消息回调实现 ---
void Application::on_mqtt_message(const std::string& topic, const std::string& payload) {
    std::cout << "[MQTT] 收到消息，主题: " << topic << std::endl;
    
    if (topic == "smarthome/discovery/announce") {
        // 处理设备发现广播
        device_manager_.handleDeviceAnnouncement(payload);
    } else if (topic.find("device/") == 0 && topic.find("/status") != std::string::npos) {
        // 处理设备状态上报：device/{deviceid}/status
        device_manager_.handleDeviceStatus(topic, payload);
        
        // ===== 关键修复：向所有客户端推送设备状态更新 =====
        try {
            // 从topic中提取deviceId: "device/{deviceid}/status"
            size_t start = topic.find("device/") + 7;
            size_t end = topic.find("/status");
            std::string deviceId = topic.substr(start, end - start);
            
            // 解析MQTT payload
            auto mqtt_data = json::parse(payload);
            
            // 从数据库获取设备的完整信息（包括设备名、类型等）
            DeviceInfo device;
            if (sql_manager_.getDeviceInfo(deviceId, device)) {
                // 构建推送给客户端的消息（符合客户端期望的格式）
                json push_message;
                push_message["msg_type"] = "device_status";
                push_message["deviceid"] = device.deviceid;
                push_message["devicename"] = device.devicename;
                push_message["type"] = device.type;
                push_message["power"] = mqtt_data.value("power", 0);
                push_message["online"] = mqtt_data.value("online", 1);
                
                // 如果是温湿度传感器，添加value1和value2
                if (mqtt_data.contains("value1")) {
                    if (mqtt_data["value1"].is_number_integer()) {
                        push_message["value1"] = static_cast<double>(mqtt_data["value1"].get<int>());
                    } else {
                        push_message["value1"] = mqtt_data["value1"].get<double>();
                    }
                }
                if (mqtt_data.contains("value2")) {
                    if (mqtt_data["value2"].is_number_integer()) {
                        push_message["value2"] = static_cast<double>(mqtt_data["value2"].get<int>());
                    } else {
                        push_message["value2"] = mqtt_data["value2"].get<double>();
                    }
                }
                
                std::string push_str = push_message.dump();
                std::cout << "[推送] 向所有客户端广播设备状态: " << push_str << std::endl;
                
                // 向所有连接的客户端广播
                broadcast_to_all_clients(push_str);
            } else {
                std::cout << "[推送] 设备 " << deviceId << " 不在数据库中，跳过推送" << std::endl;
            }
        } catch (std::exception& e) {
            std::cerr << "[推送] 构建推送消息失败: " << e.what() << std::endl;
        }
    }
    // 未来可以添加更多的主题处理
}

void Application::on_client_disconnected(int clientfd) {
    std::cout << "应用层收到客户端 " << clientfd << " 断开连接通知" << std::endl;
    
    // 从连接列表中移除
    {
        std::lock_guard<std::mutex> lock(clients_mutex_);
        connected_clients_.erase(clientfd);
        std::cout << "已从连接列表移除客户端 " << clientfd << "，当前连接数: " << connected_clients_.size() << std::endl;
    }
}

// --- 向所有客户端广播消息 ---
void Application::broadcast_to_all_clients(const std::string& json_message) {
    ParsePacket packet;
    std::vector<uint8_t> sendPacket = packet.makePacket(json_message, 0xBB);
    
    std::lock_guard<std::mutex> lock(clients_mutex_);
    std::cout << "[广播] 向 " << connected_clients_.size() << " 个客户端发送消息" << std::endl;
    
    for (int clientfd : connected_clients_) {
        int sent = send(clientfd, sendPacket.data(), sendPacket.size(), 0);
        if (sent < 0) {
            std::cerr << "[广播] 发送到客户端 " << clientfd << " 失败: " << strerror(errno) << std::endl;
        } else {
            std::cout << "[广播] 成功发送到客户端 " << clientfd << std::endl;
        }
    }
}

void Application::cleanup() {
    if (!is_running_) return;

    std::cout << "正在关闭应用程序..." << std::endl;
    is_running_ = false;
    
    if (pool_) {
        destroy_thread_pool(pool_);
        pool_ = nullptr;
    }
    
    mqtt_client_.loop_stop();
    ipc_manager_.Shutdown();

    std::cout << "清理完成" << std::endl;
}
