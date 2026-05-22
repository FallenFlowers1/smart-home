#include "Config.h"
#include "json.hpp"
#include "AESCrypto.h"
#include <fstream>
#include <iostream>

using json = nlohmann::json;

// 初始化静态成员变量 - 默认值
// 数据库配置
std::string Config::DB_HOST = "127.0.0.1";
std::string Config::DB_USER = "root";
std::string Config::DB_PASSWORD = "123456";
std::string Config::DB_NAME = "smart_home";
unsigned int Config::DB_PORT = 3306;

// MQTT配置
std::string Config::MQTT_HOST = "127.0.0.1";
int Config::MQTT_PORT = 1883;
std::string Config::MQTT_CLIENT_ID = "smart_home_server";

// TCP服务器配置
std::string Config::TCP_HOST = "0.0.0.0";
std::string Config::TCP_PORT = "8888";

// HTTP服务器配置
std::string Config::HTTP_HOST = "0.0.0.0";
int Config::HTTP_PORT = 8888;

// 人脸识别配置
std::string Config::FACE_MODEL_PATH = "./models";
bool Config::FACE_RECOGNITION_ENABLE = true;

// 安全配置
std::string Config::AES_KEY = "MySecretKey123456789012345678901"; // 默认32字节密钥
bool Config::ENCRYPTION_ENABLED = true;

// 邮箱配置
std::string Config::EMAIL_SMTP_SERVER = "smtp.qq.com";
int Config::EMAIL_SMTP_PORT = 465;
std::string Config::EMAIL_USERNAME = "";
std::string Config::EMAIL_PASSWORD = "";
std::string Config::EMAIL_FROM_NAME = "SmartHome Server";

// 线程池配置
int Config::THREAD_POOL_WORKER_COUNT = 4;

// 日志配置
std::string Config::LOG_LEVEL = "info";
bool Config::LOG_TO_FILE = true;
std::string Config::LOG_FILE_PATH = "./logs/server.log";

bool Config::load(const std::string& config_file) {
    try {
        std::ifstream file(config_file);
        if (!file.is_open()) {
            std::cerr << "⚠️  无法打开配置文件: " << config_file << std::endl;
            std::cerr << "   使用默认配置运行" << std::endl;
            return false;
        }
        
        json config_json;
        file >> config_json;
        file.close();
        
        std::cout << "✅ 成功加载配置文件: " << config_file << std::endl;
        
        // 读取数据库配置
        if (config_json.contains("database")) {
            auto& db = config_json["database"];
            if (db.contains("host")) DB_HOST = db["host"].get<std::string>();
            if (db.contains("port")) DB_PORT = db["port"].get<unsigned int>();
            if (db.contains("user")) DB_USER = db["user"].get<std::string>();
            if (db.contains("password")) DB_PASSWORD = db["password"].get<std::string>();
            if (db.contains("database")) DB_NAME = db["database"].get<std::string>();
        }
        
        // 读取TCP服务器配置
        if (config_json.contains("tcp_server")) {
            auto& tcp = config_json["tcp_server"];
            if (tcp.contains("host")) TCP_HOST = tcp["host"].get<std::string>();
            if (tcp.contains("port")) TCP_PORT = tcp["port"].get<std::string>();
        }
        
        // 读取HTTP服务器配置
        if (config_json.contains("http_server")) {
            auto& http = config_json["http_server"];
            if (http.contains("host")) HTTP_HOST = http["host"].get<std::string>();
            if (http.contains("port")) HTTP_PORT = http["port"].get<int>();
        }
        
        // 读取MQTT配置
        if (config_json.contains("mqtt")) {
            auto& mqtt = config_json["mqtt"];
            if (mqtt.contains("host")) MQTT_HOST = mqtt["host"].get<std::string>();
            if (mqtt.contains("port")) MQTT_PORT = mqtt["port"].get<int>();
            if (mqtt.contains("client_id")) MQTT_CLIENT_ID = mqtt["client_id"].get<std::string>();
        }
        
        // 读取安全配置
        if (config_json.contains("security")) {
            auto& security = config_json["security"];
            if (security.contains("aes_key")) {
                std::string key_str = security["aes_key"].get<std::string>();
                
                // 判断是十六进制格式还是ASCII格式
                if (key_str.length() == 64) {
                    // 64个字符，可能是十六进制格式（代表32字节）
                    bool is_hex = true;
                    for (char c : key_str) {
                        if (!isxdigit(c)) {
                            is_hex = false;
                            break;
                        }
                    }
                    
                    if (is_hex) {
                        // 十六进制格式：将hex字符串转换为32字节
                        std::cout << "🔑 检测到十六进制格式密钥，正在转换..." << std::endl;
                        AES_KEY = "";
                        for (size_t i = 0; i < key_str.length(); i += 2) {
                            std::string byte_str = key_str.substr(i, 2);
                            char byte = (char)strtol(byte_str.c_str(), nullptr, 16);
                            AES_KEY += byte;
                        }
                        std::cout << "✅ 密钥已转换为32字节二进制格式" << std::endl;
                    } else {
                        // 虽然是64个字符，但不是纯十六进制，当作ASCII密钥（会被截断）
                        AES_KEY = key_str;
                        std::cerr << "⚠️  密钥长度64字节，将截断为32字节" << std::endl;
                    }
                } else if (key_str.length() == 32) {
                    // 32个字符，直接作为ASCII密钥
                    std::cout << "🔑 检测到ASCII格式密钥（32字节）" << std::endl;
                    AES_KEY = key_str;
                } else {
                    // 其他长度
                    std::cerr << "⚠️  AES密钥长度异常: " << key_str.length() << " 字节" << std::endl;
                    std::cerr << "   标准长度: 32字节(ASCII) 或 64字符(十六进制)" << std::endl;
                    AES_KEY = key_str;
                }
                
                std::cout << "   实际密钥长度: " << AES_KEY.length() << " 字节" << std::endl;
                
                // 调试：打印密钥的十六进制表示
                std::cout << "   密钥(HEX): ";
                for (size_t i = 0; i < AES_KEY.length(); i++) {
                    printf("%02x", (unsigned char)AES_KEY[i]);
                }
                std::cout << std::endl;
            }
            if (security.contains("enable_encryption")) {
                ENCRYPTION_ENABLED = security["enable_encryption"].get<bool>();
            }
        }
        
        // 读取邮箱配置
        if (config_json.contains("email")) {
            auto& email = config_json["email"];
            if (email.contains("smtp_server")) EMAIL_SMTP_SERVER = email["smtp_server"].get<std::string>();
            if (email.contains("smtp_port")) EMAIL_SMTP_PORT = email["smtp_port"].get<int>();
            if (email.contains("username")) EMAIL_USERNAME = email["username"].get<std::string>();
            if (email.contains("password")) EMAIL_PASSWORD = email["password"].get<std::string>();
            if (email.contains("from_name")) EMAIL_FROM_NAME = email["from_name"].get<std::string>();
        }
        
        // 读取人脸识别配置
        if (config_json.contains("face_recognition")) {
            auto& face = config_json["face_recognition"];
            if (face.contains("model_path")) FACE_MODEL_PATH = face["model_path"].get<std::string>();
            if (face.contains("enable")) FACE_RECOGNITION_ENABLE = face["enable"].get<bool>();
        }
        
        // 读取线程池配置
        if (config_json.contains("thread_pool")) {
            auto& pool = config_json["thread_pool"];
            if (pool.contains("worker_count")) THREAD_POOL_WORKER_COUNT = pool["worker_count"].get<int>();
        }
        
        // 读取日志配置
        if (config_json.contains("logging")) {
            auto& logging = config_json["logging"];
            if (logging.contains("level")) LOG_LEVEL = logging["level"].get<std::string>();
            if (logging.contains("log_to_file")) LOG_TO_FILE = logging["log_to_file"].get<bool>();
            if (logging.contains("log_file_path")) LOG_FILE_PATH = logging["log_file_path"].get<std::string>();
        }
        
        std::cout << "📝 配置摘要:" << std::endl;
        std::cout << "   数据库: " << DB_HOST << ":" << DB_PORT << "/" << DB_NAME << std::endl;
        std::cout << "   TCP服务: " << TCP_HOST << ":" << TCP_PORT << std::endl;
        std::cout << "   MQTT: " << MQTT_HOST << ":" << MQTT_PORT << std::endl;
        std::cout << "   加密: " << (ENCRYPTION_ENABLED ? "启用" : "禁用") << std::endl;
        std::cout << "   线程池: " << THREAD_POOL_WORKER_COUNT << " 个工作线程" << std::endl;
        
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ 加载配置文件失败: " << e.what() << std::endl;
        std::cerr << "   使用默认配置运行" << std::endl;
        return false;
    }
}

bool Config::save(const std::string& config_file) {
    try {
        json config_json;
        
        // 数据库配置
        config_json["database"]["host"] = DB_HOST;
        config_json["database"]["port"] = DB_PORT;
        config_json["database"]["user"] = DB_USER;
        config_json["database"]["password"] = DB_PASSWORD;
        config_json["database"]["database"] = DB_NAME;
        
        // TCP配置
        config_json["tcp_server"]["host"] = TCP_HOST;
        config_json["tcp_server"]["port"] = TCP_PORT;
        
        // MQTT配置
        config_json["mqtt"]["host"] = MQTT_HOST;
        config_json["mqtt"]["port"] = MQTT_PORT;
        config_json["mqtt"]["client_id"] = MQTT_CLIENT_ID;
        
        // 安全配置
        config_json["security"]["aes_key"] = AES_KEY;
        config_json["security"]["enable_encryption"] = ENCRYPTION_ENABLED;
        
        // 邮箱配置
        config_json["email"]["smtp_server"] = EMAIL_SMTP_SERVER;
        config_json["email"]["smtp_port"] = EMAIL_SMTP_PORT;
        config_json["email"]["username"] = EMAIL_USERNAME;
        config_json["email"]["password"] = EMAIL_PASSWORD;
        config_json["email"]["from_name"] = EMAIL_FROM_NAME;
        
        // 人脸识别配置
        config_json["face_recognition"]["model_path"] = FACE_MODEL_PATH;
        config_json["face_recognition"]["enable"] = FACE_RECOGNITION_ENABLE;
        
        // 线程池配置
        config_json["thread_pool"]["worker_count"] = THREAD_POOL_WORKER_COUNT;
        
        // 日志配置
        config_json["logging"]["level"] = LOG_LEVEL;
        config_json["logging"]["log_to_file"] = LOG_TO_FILE;
        config_json["logging"]["log_file_path"] = LOG_FILE_PATH;
        
        std::ofstream file(config_file);
        if (!file.is_open()) {
            std::cerr << "无法写入配置文件: " << config_file << std::endl;
            return false;
        }
        
        file << config_json.dump(2) << std::endl;
        file.close();
        
        std::cout << "✅ 配置已保存到: " << config_file << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "保存配置文件失败: " << e.what() << std::endl;
        return false;
    }
}

std::string Config::generateAndSaveAESKey() {
    AES_KEY = AESCrypto::generateRandomKey();
    if (save()) {
        std::cout << "✅ 新的AES密钥已生成并保存" << std::endl;
        std::cout << "⚠️  请将此密钥同步到客户端！" << std::endl;
        return AES_KEY;
    }
    return "";
}



