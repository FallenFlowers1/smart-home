#ifndef JSONHELPER_H
#define JSONHELPER_H
using namespace std;
#include "json.hpp"
#include "protocol.h"


// 注册/通用响应类
class Response {
public:
    // 旧的方法（可以保留或删除）
    string makeRegisterResponse(int code, const string& error);
    
    // 新的通用响应方法
    string makeResponse(const ServiceResult& result);
};

// ��ȡ�û��������͸�����
class GetUserJsonHelper {
public:
   
     string GetUserType(const string& jsonStr);
};

// ע�����������
class RegisterJsonHelper {
public:
    
     bool Parse(const string& jsonStr, RegisterRequest& info);
};
class RegisterIdentifyJsonHelper{

     public:
     bool Parse(const string& jsonStr,RegisterIdentifyRequest& info);
};

// ��¼���������
class LoginJsonHelper {
public:
   
     bool Parse(const string& jsonStr, LoginRequest& info);
};

// �޸��������������
class UpdateJsonHelper {
public:
   
     bool Parse(const string& jsonStr, UpdatePasswordRequest& info);
};

// 忘记密码请求解析器
class ForgetRequestJsonHelper {
public:
     bool Parse(const string& jsonStr, ForgetRequest& info);
};

// 忘记密码验证与重置解析器
class ForgetRequestIdentyJsonHelper {
public:
     bool Parse(const string& jsonStr, ForgetRequestIdenty& info);
};

// 设备控制请求解析器
class DeviceControlJsonHelper {
public:
     bool Parse(const string& jsonStr, DeviceControlRequest& info);
};

#endif
