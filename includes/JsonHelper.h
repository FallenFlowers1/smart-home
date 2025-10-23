#ifndef JSONHELPER_H
#define JSONHELPER_H
using namespace std;
#include "json.hpp"
#include "protocol.h"


// ע��/ͨ����Ӧ��
class Response {
public:
   
     string makeRegisterResponse(int code, const string& error);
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

#endif
