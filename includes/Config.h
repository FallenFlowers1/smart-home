#ifndef CONFIG_H
#define CONFIG_H

#include <string>

// 智能家居服务器配置类
class Config {
public:
    // 数据库配置
    static std::string DB_HOST;
    static std::string DB_USER;
    static std::string DB_PASSWORD;
    static std::string DB_NAME;
    static unsigned int DB_PORT;
    
    // MQTT配置
    static std::string MQTT_HOST;
    static int MQTT_PORT;
    static std::string MQTT_CLIENT_ID;
    
    // TCP服务器配置
    static std::string TCP_HOST;
    static std::string TCP_PORT;
    
    // HTTP服务器配置
    static std::string HTTP_HOST;
    static int HTTP_PORT;
    
    // 人脸识别配置
    static std::string FACE_MODEL_PATH;
    static bool FACE_RECOGNITION_ENABLE;
    
    // 安全配置
    static std::string AES_KEY;
    static bool ENCRYPTION_ENABLED;
    
    // 邮箱配置
    static std::string EMAIL_SMTP_SERVER;
    static int EMAIL_SMTP_PORT;
    static std::string EMAIL_USERNAME;
    static std::string EMAIL_PASSWORD;
    static std::string EMAIL_FROM_NAME;
    
    // 线程池配置
    static int THREAD_POOL_WORKER_COUNT;
    
    // 日志配置
    static std::string LOG_LEVEL;
    static bool LOG_TO_FILE;
    static std::string LOG_FILE_PATH;
    
    // 加载配置从JSON文件
    static bool load(const std::string& config_file = "config.json");
    
    // 保存当前配置到文件
    static bool save(const std::string& config_file = "config.json");
    
    // 生成随机AES密钥并保存到配置文件
    static std::string generateAndSaveAESKey();
};

#endif // CONFIG_H

