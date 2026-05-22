#include "JsonHelper.h"
#include <iostream>

using json = nlohmann::json;
using std::string;




string Response::makeRegisterResponse(int code, const string &message)
{
    json j;
    j["code"] = code;
    j["message"] = message;
    return j.dump();
}

// 通用响应方法：将 ServiceResult 转换为 JSON 字符串
string Response::makeResponse(const ServiceResult& result)
{
    json j;
    j["code"] = toHttpCode(result.code);     // 将 ServiceCode 转换为 HTTP 状态码
    j["message"] = result.message;            // 设置消息
    j["data"] = result.data;                  // 设置数据（可以是 null、对象、数组等）
    return j.dump();                          // 转换为 JSON 字符串
}

bool RegisterJsonHelper::Parse(const string& jsonStr, RegisterRequest& info)
{
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("username") || !j.contains("password"))
            return false;
        if (!j["username"].is_string() || !j["password"].is_string())
            return false;
        info.username = j["username"];
        info.password = j["password"];
        
        return true;
    }
    catch (...) {
        return false;
    }
}

bool LoginJsonHelper::Parse(const string& jsonStr, LoginRequest& info)
{
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("username") || !j.contains("password"))
            return false;
        if (!j["username"].is_string() || !j["password"].is_string())
            return false;
        info.username = j["username"];
        info.password = j["password"];
        return true;
    }
    catch (...) {
        return false;
    }
}

bool UpdateJsonHelper::Parse(const string& jsonStr, UpdatePasswordRequest& info)
{
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("username") || !j.contains("password") || !j.contains("identify"))
            return false;
        if (!j["username"].is_string() || !j["password"].is_string() || !j["identify"].is_string())
            return false;
        info.username = j["username"];
        info.password = j["password"];
        info.identify = j["identify"];
        return true;
    }
    catch (...) {
        return false;
    }
}

string GetUserJsonHelper::GetUserType(const string &jsonStr)
{
    try {
        json j = json::parse(jsonStr);
        
        // 按优先级检查不同的字段
        if (j.contains("user") && j["user"].is_string()) {
            std::string type = j["user"].get<string>();
            std::cout << "[GetUserType] 识别到 user 类型: " << type << std::endl;
            return type;
        }
        if (j.contains("device") && j["device"].is_string()) {
            std::string type = j["device"].get<string>();
            std::cout << "[GetUserType] 识别到 device 类型: " << type << std::endl;
            return type;
        }
        if (j.contains("room") && j["room"].is_string()) {
            std::string type = j["room"].get<string>();
            std::cout << "[GetUserType] 识别到 room 类型: " << type << std::endl;
            return type;
        }
        
        std::cout << "[GetUserType] 未识别到任何请求类型" << std::endl;
        return "";
    }
    catch (const std::exception& e) {
        std::cout << "[GetUserType] 解析异常: " << e.what() << std::endl;
        return "";
    }
    catch (...) {
        std::cout << "[GetUserType] 未知异常" << std::endl;
        return "";
    }
}

bool RegisterIdentifyJsonHelper::Parse(const string &jsonStr, RegisterIdentifyRequest &info)
{
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("username") || !j.contains("password")||!j.contains("identify"))
            return false;
        if (!j["username"].is_string() || !j["password"].is_string())
            return false;
        info.username = j["username"];
        info.password = j["password"];
        info.identify = j["identify"];
        return true;
    }
    catch (...) {
        return false;
    }
    return false;
}

bool ForgetRequestJsonHelper::Parse(const string& jsonStr, ForgetRequest& info)
{
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("username"))
            return false;
        if (!j["username"].is_string())
            return false;
        info.username = j["username"];
        return true;
    }
    catch (...) {
        return false;
    }
}

bool ForgetRequestIdentyJsonHelper::Parse(const string& jsonStr, ForgetRequestIdenty& info)
{
    try {
        json j = json::parse(jsonStr);
        
        std::cout << "[JSON解析] ForgetRequestIdentyJsonHelper 开始解析" << std::endl;
        std::cout << "[JSON解析] 原始JSON: " << jsonStr << std::endl;
        
        // 检查必需字段
        if (!j.contains("username")) {
            std::cout << "[JSON解析] 错误: 缺少 username 字段" << std::endl;
            return false;
        }
        if (!j.contains("identify")) {
            std::cout << "[JSON解析] 错误: 缺少 identify 字段" << std::endl;
            return false;
        }
        
        // 兼容两种密码字段名：password 或 newpassword
        bool hasPassword = j.contains("password") && j["password"].is_string();
        bool hasNewPassword = j.contains("newpassword") && j["newpassword"].is_string();
        
        std::cout << "[JSON解析] hasPassword=" << hasPassword << ", hasNewPassword=" << hasNewPassword << std::endl;
        
        if (!hasPassword && !hasNewPassword) {
            std::cout << "[JSON解析] 错误: 缺少 password 或 newpassword 字段" << std::endl;
            return false;
        }
            
        if (!j["username"].is_string() || !j["identify"].is_string()) {
            std::cout << "[JSON解析] 错误: username 或 identify 字段类型不正确" << std::endl;
            return false;
        }
            
        info.username = j["username"];
        info.identify = j["identify"];
        
        // 优先使用 newpassword，如果没有则使用 password
        if (hasNewPassword) {
            info.newpassword = j["newpassword"];
            std::cout << "[JSON解析] 使用 newpassword 字段" << std::endl;
        } else {
            info.newpassword = j["password"];
            std::cout << "[JSON解析] 使用 password 字段" << std::endl;
        }
        
        std::cout << "[JSON解析] 成功解析 - username=" << info.username 
                  << ", identify=" << info.identify 
                  << ", password=" << info.newpassword << std::endl;
        
        return true;
    }
    catch (const std::exception& e) {
        std::cout << "[JSON解析] 异常: " << e.what() << std::endl;
        return false;
    }
    catch (...) {
        std::cout << "[JSON解析] 未知异常" << std::endl;
        return false;
    }
}

bool DeviceControlJsonHelper::Parse(const string& jsonStr, DeviceControlRequest& info)
{
    try {
        json j = json::parse(jsonStr);
        // 必需字段
        if (!j.contains("token") || !j.contains("deviceid") || !j.contains("command"))
            return false;
        if (!j["token"].is_string() || !j["deviceid"].is_string() || !j["command"].is_string())
            return false;
        
        info.token = j["token"];
        info.deviceid = j["deviceid"];
        info.command = j["command"];
        
        // 可选字段
        if (j.contains("value1") && j["value1"].is_string()) {
            info.value1 = j["value1"];
        } else {
            info.value1 = "";
        }
        
        if (j.contains("value2") && j["value2"].is_string()) {
            info.value2 = j["value2"];
        } else {
            info.value2 = "";
        }
        
        return true;
    }
    catch (...) {
        return false;
    }
}