#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <string>
#include <vector>
#include "json.hpp"
// 1. 定义通用的业务结果状态码
enum class ServiceCode {
    Success,            // 操作成功
    Failed,             // 通用失败
    NotFound,           // 资源未找到 (例如，用户不存在)
    AlreadyExists,      // 资源已存在 (例如，用户已注册)
    InvalidCredentials, // 凭证无效 (例如，密码错误)
    InvalidInput,       // 输入无效 (例如，邮箱格式错误)
    PermissionDenied,   // 权限不足
    InternalError       // 服务器内部错误 (例如，数据库连接失败)
};

// 将 ServiceCode 转换为 HTTP 状态码
inline int toHttpCode(ServiceCode code) {
    switch (code) {
        case ServiceCode::Success:
            return 200;  // OK
        case ServiceCode::Failed:
            return 400;  // Bad Request
        case ServiceCode::NotFound:
            return 404;  // Not Found
        case ServiceCode::AlreadyExists:
            return 409;  // Conflict
        case ServiceCode::InvalidCredentials:
            return 401;  // Unauthorized
        case ServiceCode::InvalidInput:
            return 400;  // Bad Request
        case ServiceCode::PermissionDenied:
            return 403;  // Forbidden
        case ServiceCode::InternalError:
            return 500;  // Internal Server Error
        default:
            return 500;  // 默认返回服务器错误
    }
}

// 2. 定义通用的业务响应结构体
struct ServiceResult {
    ServiceCode code;
    std::string message;
    nlohmann ::json data;
    // 一个方便的静态工厂函数，用于快速创建成功结果
    static ServiceResult OK(const std::string& msg = "Success",
                            const nlohmann::json& d = nullptr) {
        return {ServiceCode::Success, msg,d};
    }

    // 一个方便的静态工厂函数，用于快速创建失败结果
    static ServiceResult Error(ServiceCode errorCode,
                               const std::string& msg,
                               const nlohmann::json& d = nullptr) {
        return {errorCode, msg,d};
    }
};

using std::string;

// ע
struct RegisterRequest {
    string user;      // "register"
    string username;
    string password;
};
//ע֤
struct RegisterIdentifyRequest {
    string user;      // "userregisteridentify"
    string username;
    string password;
    string identify;
};

// ¼
struct LoginRequest {
    string user;      // "logging"
    string username;
    string password;
};

//
struct ForgetRequest {
    string user;      // "getSecret "
    string username;
    
};

struct ForgetRequestIdenty{
    string user;      // "forgetidentify "
    string username;
    string identify;
    string  newpassword; 

};

// ޸
struct UpdatePasswordRequest {
    string user;      // "useridentify"
    string username;
    string password;
    string identify;
};

// ==================== 设备管理相关 ====================

// 设备添加请求
struct DeviceAddRequest {
    string device;      // "deviceadd"
    string token;
    string roomname;    // 注意：用的是roomname不是roomid
    string deviceid;
    string devicename;
    string type;
};

// 设备删除请求
struct DeviceDeleteRequest {
    string device;      // "devicedelete"
    string token;
    string deviceid;
};

// 设备扫描请求
struct DeviceScanRequest {
    string device;      // "devicescan"
    string token;
};

// 设备控制请求
struct DeviceControlRequest {
    string device;      // "devicecontrol"
    string token;
    string deviceid;
    string command;     // turn_on, turn_off, set_value
    string value1;      // 可选参数
    string value2;      // 可选参数
};

// ==================== 房间管理相关 ====================

// 房间添加请求
struct RoomAddRequest {
    string room;        // "roomadd"
    string token;
    string roomname;
    string type;        // 房间类型
};

// 房间删除请求
struct RoomDeleteRequest {
    string room;        // "roomdelete"
    string token;
    string roomname;
};

// ==================== 人脸识别相关 ====================

// 人脸添加请求
struct FaceAddRequest {
    string user;        // "face_add"
    string token;
    string userid;      // 用户ID
    string image;       // base64编码的图片
};

// 人脸搜索请求
struct FaceSearchRequest {
    string user;        // "face_search"
    string token;
    string image;       // base64编码的图片
};

// 人脸更新请求
struct FaceUpdateRequest {
    string user;        // "face_update"
    string token;
    string userid;
    string image;       // base64编码的新图片
};

// 人脸删除请求
struct FaceDeleteRequest {
    string user;        // "face_delete"
    string token;
    string userid;
};

#endif
