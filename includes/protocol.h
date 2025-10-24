#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <string>
#include <vector>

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

// 2. 定义通用的业务响应结构体
struct ServiceResult {
    ServiceCode code;
    std::string message;

    // 一个方便的静态工厂函数，用于快速创建成功结果
    static ServiceResult OK(const std::string& msg = "Success") {
        return {ServiceCode::Success, msg};
    }

    // 一个方便的静态工厂函数，用于快速创建失败结果
    static ServiceResult Error(ServiceCode errorCode, const std::string& msg) {
        return {errorCode, msg};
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

#endif
