#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <string>
using std::string;

// ע���
struct RegisterRequest {
    string user;      // "register"
    string username;
    string password;
};
//ע����֤����
struct RegisterIdentifyRequest {
    string user;      // "userregisteridentify"
    string username;
    string password;
    string identify;
};

// ��¼��
struct LoginRequest {
    string user;      // "logging"
    string username;
    string password;
};

// ���������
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

// �޸������
struct UpdatePasswordRequest {
    string user;      // "useridentify"
    string username;
    string password;
    string identify;
};

#endif
